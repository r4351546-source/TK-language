# Злиття станів пам’яті (`MemoryStateMerger`)

**Мова:** Українська | [English](../../en/safetifier/memory-state-merging.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_static_analysis/safetifier/state/{memory_state_merging.h, src/memory_state_merging.cpp}`  
**Ціль CMake:** `tkc_sftr_state`

`MemoryStateMerger` реалізує абстрактний оператор об’єднання ($\sqcup$), що поєднує значення `MemoryState` зі збіжних шляхів потоку керування. Його викликає `DataFlowSolver::mergePredecessors()` щоразу, коли базовий блок CFG має вхідні стани від попередників.

---

## 2. Призначення та відповідальність

- Консервативно об’єднувати записи `AllocationInfo`, коли шляхи розходяться щодо стану життєвого циклу, власника або походження з купи.
- Об’єднувати записи `PointerInfo`, обчислюючи теоретико-множинне об’єднання `targets` і консервативне поширення `mayBeNull`.
- Обробляти асиметричні ключі (наявні лише на одному шляху) через перевантаження зі `std::optional`.
- Надавати згортку над `std::vector<MemoryState>` для вузлів злиття CFG з багатьма попередниками.

---

## 3. Архітектура

Усі методи є безстановими `public static` функціями класу `MemoryStateMerger`:

```mermaid
flowchart TD
    VEC["merge(vector&lt;MemoryState&gt;)"] --> BIN["merge(state1, state2)"]
    BIN --> ALLOC["mergeAllocation(optional&lt;AllocationInfo&gt;, optional&lt;AllocationInfo&gt;)"]
    BIN --> PTR["mergePointer(optional&lt;PointerInfo&gt;, optional&lt;PointerInfo&gt;)"]
    ALLOC --> ALLOC2["mergeAllocation(AllocationInfo, AllocationInfo)"]
    PTR --> PTR2["mergePointer(PointerInfo, PointerInfo)"]
```

---

## 4. Внутрішня реалізація

### 4.1 Правила об’єднання алокацій (`mergeAllocation`)

#### Перевантаження за значенням (`mergeAllocation(const AllocationInfo& a, const AllocationInfo& b)`)

```text
Вхід:  a, b (AllocationInfo)
Вихід: merged (AllocationInfo)

1. merged = a                          // успадковує a.id!
2. if a.state == b.state:
       merged.state = a.state
3. else if a.state == ESCAPED or b.state == ESCAPED:
       merged.state = ESCAPED
4. else:
       merged.state = MAYBE_FREED
5. merged.owner  = (a.owner == b.owner) ? a.owner : 0
6. merged.isHeap = a.isHeap and b.isHeap
7. return merged
```

Повна матриця злиття станів (`a.state` × `b.state`):

| `a.state` \ `b.state` | `LIVE` | `FREED` | `MAYBE_FREED` | `ESCAPED` | `UNKNOWN` |
|---|---|---|---|---|---|
| `LIVE` | `LIVE` | `MAYBE_FREED` | `MAYBE_FREED` | `ESCAPED` | `MAYBE_FREED` |
| `FREED` | `MAYBE_FREED` | `FREED` | `MAYBE_FREED` | `ESCAPED` | `MAYBE_FREED` |
| `MAYBE_FREED` | `MAYBE_FREED` | `MAYBE_FREED` | `MAYBE_FREED` | `ESCAPED` | `MAYBE_FREED` |
| `ESCAPED` | `ESCAPED` | `ESCAPED` | `ESCAPED` | `ESCAPED` | `ESCAPED` |
| `UNKNOWN` | `MAYBE_FREED` | `MAYBE_FREED` | `MAYBE_FREED` | `ESCAPED` | `UNKNOWN` |

#### Перевантаження зі `std::optional` (`mergeAllocation(opt a, opt b)`)

- Якщо `a && b` → `mergeAllocation(*a, *b)`.
- Якщо лише `a` → повертає `*a` **без змін**.
- Якщо лише `b` → повертає `*b` **без змін**.
- Якщо жодного → повертає `AllocationInfo{}` (увага: `AllocationInfo::id` **не** має ініціалізатора за замовчуванням у `memory_state.h`, тож `id` лишається **неініціалізованим**!).

#### Тонкі деталі на рівні полів

- **`id`:** `merged = a` копіює `a.id`. При виклику з `merge(state1, state2)` на спільних ключах `a.id == b.id == id`. При прямому виклику з різними `id` мовчки перемагає `a.id`.
- **`owner`:** зберігається лише при збігу на обох шляхах (`a.owner == b.owner`); інакше скидається в `0` («немає єдиного власника»).
- **`isHeap`:** кон’юнкція (`a.isHeap && b.isHeap`). Якщо на одному шляху `isHeap == false`, `merged.isHeap` стає `false`, і подальший `freeAllocation()` повертатиме `NOT_HEAP`.

---

### 4.2 Правила об’єднання вказівників (`mergePointer`)

#### Перевантаження за значенням (`mergePointer(const PointerInfo& a, const PointerInfo& b)`)

```text
Вхід:  a, b (PointerInfo)
Вихід: merged (PointerInfo)

1. if a.state == b.state:
       merged.state = a.state
2. else:
       merged.state = PointerState::UNKNOWN
3. merged.targets = a.targets ∪ b.targets
4. merged.mayBeNull = a.mayBeNull or b.mayBeNull
5. if a.state == NULLPTR or b.state == NULLPTR:
       merged.mayBeNull = true
6. return merged
```

Повна матриця злиття станів вказівників (`a.state` × `b.state`):

| `a.state` \ `b.state` | `NULLPTR` | `VALID` | `DANGLING` | `UNKNOWN` |
|---|---|---|---|---|
| `NULLPTR` | `NULLPTR` (`mayBeNull=true`) | `UNKNOWN` (`mayBeNull=true`) | `UNKNOWN` (`mayBeNull=true`) | `UNKNOWN` (`mayBeNull=true`) |
| `VALID` | `UNKNOWN` (`mayBeNull=true`) | `VALID` | `UNKNOWN` | `UNKNOWN` |
| `DANGLING` | `UNKNOWN` (`mayBeNull=true`) | `UNKNOWN` | `DANGLING` | `UNKNOWN` |
| `UNKNOWN` | `UNKNOWN` (`mayBeNull=true`) | `UNKNOWN` | `UNKNOWN` | `UNKNOWN` |

#### Перевантаження зі `std::optional` (`mergePointer(opt a, opt b)`)

- Якщо `a && b` → `mergePointer(*a, *b)`.
- Якщо лише `a` → повертає `*a` **без змін** (зберігає `VALID`, `mayBeNull = false` тощо).
- Якщо лише `b` → повертає `*b` **без змін**.
- Якщо жодного → повертає `PointerInfo{}` (`state = UNKNOWN`, `targets = {}`, `mayBeNull = false`).

---

### 4.3 Повне злиття стану (`merge`)

#### Двостороннє злиття (`merge(const MemoryState& state1, const MemoryState& state2)`)

```text
Вхід:  state1, state2 (MemoryState)
Вихід: mergedState (MemoryState)

1. mergedState.nextAllocationId = max(state1.nextAllocationId, state2.nextAllocationId)
2. for (id, info1) in state1.allocations:
       if id in state2.allocations:
           mergedState.allocations[id] = mergeAllocation(info1, state2.allocations[id])
       else:
           mergedState.allocations[id] = mergeAllocation(info1, nullopt)
3. for (id, info2) in state2.allocations:
       if id not in state1.allocations:
           mergedState.allocations[id] = mergeAllocation(nullopt, info2)
4. for (var, ptr1) in state1.pointers:
       if var in state2.pointers:
           mergedState.pointers[var] = mergePointer(ptr1, state2.pointers[var])
       else:
           mergedState.pointers[var] = mergePointer(ptr1, nullopt)
5. for (var, ptr2) in state2.pointers:
       if var not in state1.pointers:
           mergedState.pointers[var] = mergePointer(nullopt, ptr2)
6. return mergedState
```

#### Векторне перевантаження (`merge(const std::vector<MemoryState>& states)`)

- Якщо `states.empty()`, повертає `MemoryState{}`.
- Ініціалізує `mergedState = states.front()`.
- У циклі `i = 1 .. states.size() - 1`: `mergedState = merge(mergedState, states[i])`.

---

### 4.4 Алгебраїчні властивості, решітка та складність

1. **Ідемпотентність:** `merge(S, S) == S` (за `stateEqual`) виконується для всіх валідних `MemoryState`.
2. **Комутативність:** для всіх ключів, спільних для `S1` і `S2`, `mergeAllocation` і `mergePointer` комутативні, а односторонні ключі дають однаковий результат незалежно від порядку аргументів.
3. **Втрата монотонності на `UNKNOWN`:** `mergeAllocation(UNKNOWN, LIVE)` дає `MAYBE_FREED`, а не `UNKNOWN`. Якщо `UNKNOWN` є верхнім елементом решітки ($\top$), злиття з `UNKNOWN` мало б залишати `UNKNOWN`.
4. **Оптимістичне одностороннє злиття:** якщо вказівник `p` ініціалізовано лише на гілці 1 (`VALID`) і не визначено на гілці 2, `merge` залишає `p` як `VALID` із `mayBeNull = false` замість розширення до `UNKNOWN` / `mayBeNull = true`.
5. **Ризик колізії `AllocationId` між гілками:** якщо `state0` має `nextAllocationId = 1`, і гілка 1 та гілка 2 незалежно викликають `createAllocation()`, обидві отримують `id = 1`. При злитті `merge(state1, state2)` помилково зливає дві різні алокації в один запис з `id = 1`!
6. **Складність:**
   - Бінарне злиття `merge`: $O(A + P + \sum |targets|)$ у середньому за часом і пам’яттю (де $A = |allocations_1| + |allocations_2|$, $P = |pointers_1| + |pointers_2|$).
   - Векторне злиття над $k$ станами: $O(k \cdot (A + P + \sum |targets|))$ у середньому, бо кожен крок створює нову копію `MemoryState`.

---

## 5. Публічний API та інтерфейси

Оголошено у `compiler/tkc_static_analysis/safetifier/state/memory_state_merging.h`:

| Метод | Сигнатура |
|---|---|
| `merge` (2 стани) | `static MemoryState merge(const MemoryState& state1, const MemoryState& state2)` |
| `merge` (N станів) | `static MemoryState merge(const std::vector<MemoryState>& states)` |
| `mergePointer` (значення) | `static PointerInfo mergePointer(const PointerInfo& a, const PointerInfo& b)` |
| `mergePointer` (optional) | `static PointerInfo mergePointer(const std::optional<PointerInfo>& a, const std::optional<PointerInfo>& b)` |
| `mergeAllocation` (значення) | `static AllocationInfo mergeAllocation(const AllocationInfo& a, const AllocationInfo& b)` |
| `mergeAllocation` (optional) | `static AllocationInfo mergeAllocation(const std::optional<AllocationInfo>& a, const std::optional<AllocationInfo>& b)` |

---

## 6. Приклади та сценарії використання

### 6.1 Умовний `free` + умовний `nullptr`

```cpp
MemoryState base;
AllocationId a = base.createAllocation(); // id = 1
base.bindPointer(10, a);

MemoryState path1 = base;
path1.freeAllocation(a);                  // alloc[1] = FREED, ptr[10] = {VALID, {1}, false}

MemoryState path2 = base;
path2.setNullPointer(10);                 // alloc[1] = LIVE,  ptr[10] = {NULLPTR, {}, true}

MemoryState joined = MemoryStateMerger::merge(path1, path2);
// joined.allocations[1].state == AllocationState::MAYBE_FREED
// joined.allocations[1].owner == 0
// joined.pointers[10].state   == PointerState::UNKNOWN
// joined.pointers[10].targets == {1}
// joined.pointers[10].mayBeNull == true
```

---

## 7. Обмеження та перевірені дефекти

1. **`UNKNOWN` + `LIVE` / `FREED` згортається у `MAYBE_FREED`** замість `UNKNOWN`.
2. **Односторонні перевантаження зі `std::optional` оптимістичні** (без розширення для неініціалізованих на іншій гілці вказівників).
3. **Неініціалізоване поле `AllocationInfo::id`** у випадку `mergeAllocation(std::nullopt, std::nullopt)`.
4. **Немає розрізнення `AllocationId` між гілками** (незалежні `createAllocation()` дають однакові ID).
5. **Немає злиття `borrowState`** (не працює з `safetifier/borrow/MemoryModel/state.h`).
6. **Багаторазове копіювання у векторному `merge`** (ліва згортка копіює `MemoryState` $k-1$ разів).
7. **Нуль модульних тестів** у `tests/`.

---

**Пов’язані матеріали:** [Індекс Safetifier](index.md) · [Модель стану пам’яті](memory-state.md) · [Dataflow і розв’язувач SAIR](sair/dataflow-and-solver.md) · [Аналіз UAF SAIR](sair/uaf-analysis.md) · [Перевірені проблеми](../development/verified-issues.md)
