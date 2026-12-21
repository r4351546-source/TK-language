# Модель стану пам’яті (`safetifier/state/`)

**Мова:** Українська | [English](../../en/safetifier/memory-state.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_static_analysis/safetifier/state/`

| Файл | Рядків | Відповідальність |
|---|---|---|
| `memory_state.h` | 96 | Базові псевдоніми (`AllocationId`, `VariableId`), переліки (`FreeResult`, `AllocationState`, `PointerState`), структури (`AllocationInfo`, `PointerInfo`, `MemoryState`) та `inline`-метод `createAllocation()` |
| `src/allocation.cxx` | 36 | `MemoryState::freeAllocation(AllocationId)` |
| `src/pointer.cpp` | 111 | `bindPointer`, `copyPointer`, `setNullPointer`, `getPointer`, `getPointerState` |

**Ціль CMake:** `tkc_sftr_state`

`MemoryState` — базова абстрактна модель пам’яті **Safetifier**. Вона спроєктована як повторно використовувана бібліотека, яку споживають `MemoryStateMerger`, **SAIR** (`cfg::analysis_state`, `dataflowAnalysis`, `DataFlowSolver`, `analyzeUAF`) та заготовка `borrow/MemoryModel/state.h`.

---

## 2. Призначення та відповідальність

`MemoryState` абстрагує поведінку купи та вказівників під час виконання у скінченні дескриптори алокацій і вказівників, придатні для прямого аналізу потоку даних:

1. **Відстеження алокацій:** виділяє унікальні монотонні значення `AllocationId` (`1, 2, 3, ...`) та зберігає стан життєвого циклу (`LIVE`, `FREED`, `MAYBE_FREED`, `ESCAPED`, `UNKNOWN`), ID власника (`VariableId`) та ознаку купового походження (`isHeap`).
2. **Відстеження точок посилання (points-to):** відображає кожен вказівник `VariableId` на `PointerInfo`, що містить множину можливих цільових `AllocationId` (`std::unordered_set<AllocationId>`), кешований `PointerState` та прапорець `mayBeNull`.
3. **Примітиви переходів:** надає явні операції мутації стану для створення алокації, деалокації, прив’язки вказівника, копіювання вказівника (аліасингу) та занулення.
4. **Похідне обчислення стану вказівника:** обчислює фактичну валідність вказівника (`getPointerState`) на вимогу за поточними станами всіх цільових алокацій, замість того щоб довіряти застарілому кешованому `PointerInfo::state`.

### Межі відповідальності

- `MemoryState` **не** відстежує вміст пам’яті *всередині* алокацій (наприклад, вказівники, записані через `STORE` в об’єкти купи або слоти стеку).
- `MemoryState` **не** відстежує розміри в байтах, зміщення, арифметику вказівників чи межі масивів.
- `MemoryState` **не** оновлює автоматично `PointerInfo::state` для всіх псевдонімів при виклику `freeAllocation()`; замість цього `getPointerState()` динамічно перевіряє `allocations`.
- `MemoryState` **не** керує ексклюзивністю позичання (`SHARED`/`MUTABLE`); це винесено до `safetifier/borrow/`.

---

## 3. Архітектура

### 3.1 Діаграма моделі даних

```mermaid
classDiagram
    class MemoryState {
        +unordered_map~AllocationId, AllocationInfo~ allocations
        +unordered_map~VariableId, PointerInfo~ pointers
        +AllocationId nextAllocationId = 1
        +createAllocation() AllocationId
        +freeAllocation(AllocationId id) FreeResult
        +setNullPointer(VariableId variable) void
        +copyPointer(VariableId destination, VariableId source) bool
        +bindPointer(VariableId variable, AllocationId allocation) bool
        +getPointerState(VariableId variable) PointerState
        +getPointer(VariableId variable) const PointerInfo*
    }
    class AllocationInfo {
        +AllocationId id
        +AllocationState state = LIVE
        +VariableId owner = 0
        +bool isHeap = true
    }
    class PointerInfo {
        +PointerState state = UNKNOWN
        +unordered_set~AllocationId~ targets
        +bool mayBeNull = false
    }
    MemoryState *-- AllocationInfo
    MemoryState *-- PointerInfo
```

### 3.2 Скінченний автомат стану алокації

```mermaid
stateDiagram-v2
    [*] --> LIVE : createAllocation()
    LIVE --> FREED : freeAllocation() [isHeap == true]
    LIVE --> MAYBE_FREED : MemoryStateMerger::merge()\nабо невизначений FREE у transferInstruction
    FREED --> MAYBE_FREED : MemoryStateMerger::merge(FREED, LIVE)
    LIVE --> ESCAPED : MemoryStateMerger::merge(LIVE, ESCAPED)
    FREED --> ESCAPED : MemoryStateMerger::merge(FREED, ESCAPED)
    MAYBE_FREED --> ESCAPED : MemoryStateMerger::merge(MAYBE_FREED, ESCAPED)
    UNKNOWN --> ESCAPED : MemoryStateMerger::merge(UNKNOWN, ESCAPED)
```

*(Примітка: сам `MemoryState` виконує лише перехід `LIVE → FREED` у `freeAllocation()`. Стани `MAYBE_FREED`, `ESCAPED` та `UNKNOWN` виникають через `MemoryStateMerger`, `dataflowAnalysis::transferInstruction` або початкову ініціалізацію викликачем.)*

### 3.3 Семантика володіння та псевдонімів

- `MemoryState` є звичайною структурою-значенням зі стандартним копіюванням і переміщенням C++. Клонування виконує глибоку копію як `allocations`, так і `pointers` (разом з усіма `std::unordered_set<AllocationId>`).
- Кілька ключів `VariableId` у `pointers` можуть одночасно містити один і той самий `AllocationId` у своїх множинах `targets` (наприклад, після `copyPointer(dst, src)`).
- `AllocationInfo::owner` зберігає один `VariableId` (за замовчуванням `0` — «без власника»). `createAllocation()` залишає `owner = 0`; `dataflowAnalysis::transferInstruction(ALLOC)` явно записує `owner = result->id`, а `freeAllocation()` скидає `owner = 0`.
- `getPointer(variable)` повертає сирий вказівник `const PointerInfo*` безпосередньо в елемент `std::unordered_map`. Він залишається валідним при вставках у `pointers` (за гарантіями `std::unordered_map`), **доки** `variable` не буде видалено або `MemoryState` не буде знищено/переміщено.

---

## 4. Внутрішня реалізація

### 4.1 Псевдоніми типів та переліки (`memory_state.h`)

```cpp
using AllocationId = uint64_t;
using VariableId   = uint64_t;
```

- **Умовні значення:** `AllocationId` починається з `1` (`nextAllocationId = 1`); `0` ніколи не генерується `createAllocation()`. Значення `VariableId = 0` слугує маркером «без власника» у `AllocationInfo::owner`.

#### `enum class FreeResult`

| Елемент | Повертається, коли |
|---|---|
| `FREED` | Алокація існувала, `isHeap == true` і `state == LIVE`; переведено в `FREED` |
| `UNKNOWN_ALLOCATION` | `id` відсутній в `allocations` |
| `DOUBLE_FREE` | `id` існує, `isHeap == true` і `state == FREED` |
| `MAYBE_FREED` | `id` існує, `isHeap == true` і `state == MAYBE_FREED` |
| `NOT_HEAP` | `id` існує та `isHeap == false` |
| `UNKNOWN_STATE` | `id` існує, `isHeap == true` і `state == ESCAPED` або `UNKNOWN` |

#### `enum class AllocationState`

| Елемент | Значення |
|---|---|
| `LIVE` | Алокація активна; доступ і звільнення допустимі |
| `FREED` | Алокацію точно звільнено |
| `MAYBE_FREED` | Алокацію звільнено принаймні на одному шляху або через неоднозначний/нульовий вказівник |
| `ESCAPED` | Алокація вийшла за межі локального контролю аналізатора (наприклад, після злиття зі шляхом escape) |
| `UNKNOWN` | Стан алокації неможливо визначити |

#### `enum class PointerState`

| Елемент | Значення |
|---|---|
| `NULLPTR` | Вказівник точно нульовий (`targets` порожня, `mayBeNull = true`) |
| `VALID` | Вказівник точно посилається на одну чи кілька `LIVE`-алокацій і `!mayBeNull` |
| `DANGLING` | Вказівник посилається на одну чи кілька `FREED`-алокацій (без `LIVE`/`MAYBE_FREED`/`ESCAPED`) |
| `UNKNOWN` | Вказівник не відстежується, неініціалізований, змішує `LIVE`+`FREED`, може бути null або вказує на `MAYBE_FREED`/`ESCAPED`/`UNKNOWN` |

---

### 4.2 `createAllocation()` (`memory_state.h:69–84`)

```cpp
AllocationId createAllocation() {
    const AllocationId id = nextAllocationId++;
    allocations.emplace(
        id,
        AllocationInfo{ id, AllocationState::LIVE, 0, true }
    );
    return id;
}
```

- **Передумови:** відсутні (припускається, що `nextAllocationId` не переповнив `UINT64_MAX`).
- **Постумови:** запис `allocations[id]` існує зі значеннями `{id, LIVE, owner=0, isHeap=true}`; `nextAllocationId` збільшено на `1`.
- **Складність:** $O(1)$ у середньому, $O(A)$ у найгіршому разі при рехешуванні.

---

### 4.3 `freeAllocation(AllocationId id)` (`src/allocation.cxx`)

```text
Вхід:  id (AllocationId)
Вихід: FreeResult

1. it = allocations.find(id)
2. if it == allocations.end():       return UNKNOWN_ALLOCATION
3. allocation = it->second
4. if not allocation.isHeap:         return NOT_HEAP
5. switch allocation.state:
6.     case LIVE:
           allocation.state = FREED
           allocation.owner = 0
           return FREED
7.     case FREED:        return DOUBLE_FREE
8.     case MAYBE_FREED:  return MAYBE_FREED
9.     case ESCAPED:      return UNKNOWN_STATE
10. return UNKNOWN_STATE   // обробляє AllocationState::UNKNOWN
```

- **Важливий інваріант:** `freeAllocation()` **ніколи** не видаляє запис `AllocationInfo` із `allocations`. Збереження запису `FREED` необхідне, щоб наступні виклики `freeAllocation(id)` виявляли `DOUBLE_FREE`, а `getPointerState()` виявляв `DANGLING` на всіх псевдонімах.
- **Важливий інваріант:** `freeAllocation()` **не** обходить `pointers` для зміни `PointerInfo::state`. Псевдоніми зберігають у таблиці `PointerInfo::state == VALID`; викликачі повинні користуватися `getPointerState()` (або перевіряти `allocations`), щоб побачити `DANGLING`.
- **Складність:** у середньому $O(1)$.

---

### 4.4 Прив’язка, копіювання та занулення вказівників (`src/pointer.cpp`)

#### `bindPointer(VariableId variable, AllocationId allocation)`

1. Перевіряє `if (!allocations.contains(allocation)) return false;`.
2. Створює `PointerInfo pointer`: `state = PointerState::VALID`, `targets = { allocation }`, `mayBeNull = false`.
3. Викликає `pointers.insert_or_assign(variable, std::move(pointer))`.
4. Повертає `true`.

**Крайній випадок:** повторна прив’язка змінної, яка раніше вказувала на `alloc 1`, перезаписує її множину `targets` на `{ alloc 2 }` та скидає `mayBeNull = false`.

#### `copyPointer(VariableId destination, VariableId source)`

1. Шукає `source` у `pointers`. Якщо відсутній — повертає `false` **без** зміни `pointers[destination]`.
2. Копіює `it->second` (`PointerInfo`) через `pointers.insert_or_assign(destination, it->second)`.
3. Повертає `true`.

**Крайній випадок:** самокопіювання (`copyPointer(x, x)`) знаходить `x`, копіює його `PointerInfo` та перезаписує назад.

#### `setNullPointer(VariableId variable)`

1. Створює `PointerInfo`: `state = PointerState::NULLPTR`, `targets = {}`, `mayBeNull = true`.
2. Викликає `pointers.insert_or_assign(variable, std::move(pointer))`.

#### `getPointer(VariableId variable) const`

Повертає `&it->second`, якщо ключ знайдено в `pointers`, інакше `nullptr`.

---

### 4.5 Похідний запит `getPointerState(VariableId variable) const` (`src/pointer.cpp:52–109`)

```text
Вхід:  variable (VariableId)
Вихід: PointerState

1.  if variable not in pointers: return UNKNOWN
2.  pointer = pointers[variable]
3.  if pointer.targets is empty:
4.      if pointer.state == NULLPTR: return NULLPTR
5.      return UNKNOWN
6.  hasLive = false; hasFreed = false
7.  for id in pointer.targets:
8.      if id not in allocations: return UNKNOWN
9.      switch allocations[id].state:
10.         case LIVE:        hasLive = true
11.         case FREED:       hasFreed = true
12.         case MAYBE_FREED: return UNKNOWN
13.         case ESCAPED:     return UNKNOWN
14.         // ДЕФЕКТ: AllocationState::UNKNOWN пропущено у цьому switch!
15. if hasLive and hasFreed: return UNKNOWN
16. if hasFreed:             return DANGLING
17. if pointer.mayBeNull:    return UNKNOWN
18. if hasLive:              return VALID
19. return UNKNOWN
```

#### Повна таблиця істинності `getPointerState` (непорожня `targets`)

| Стани алокацій у `targets` | `mayBeNull` | Повернутий `PointerState` | Очікувано? |
|---|---|---|---|
| `{LIVE}` | `false` | `VALID` | Так |
| `{LIVE}` | `true` | `UNKNOWN` | Так (може бути null) |
| `{FREED}` | `false` | `DANGLING` | Так |
| `{FREED}` | `true` | **`DANGLING`** | Нюанс: `hasFreed` перевіряється до `mayBeNull` |
| `{LIVE, FREED}` | `false` або `true` | `UNKNOWN` | Так |
| Будь-що з `MAYBE_FREED` або `ESCAPED` | `false` або `true` | `UNKNOWN` | Так |
| Будь-що з відсутнім `AllocationId` | `false` або `true` | `UNKNOWN` | Так |
| Лише `{UNKNOWN}` | `false` або `true` | `UNKNOWN` (фінальний return) | Так |
| `{LIVE, UNKNOWN}` | `false` | **`VALID`** | **Дефект:** `AllocationState::UNKNOWN` пропускається! |
| `{FREED, UNKNOWN}` | `false` | **`DANGLING`** | **Дефект:** `AllocationState::UNKNOWN` пропускається! |

**Перевірений дефект у `getPointerState`:** оператор `switch (allocation->second.state)` має гілки для `LIVE`, `FREED`, `MAYBE_FREED` і `ESCAPED`, але **пропускає `AllocationState::UNKNOWN`**. Коли `targets` містить `{1, 2}`, де `1` — `LIVE`, а `2` — `UNKNOWN`, алокація `2` мовчки ігнорується, і функція помилково повертає `PointerState::VALID`!

**Складність:** у середньому $O(|targets|)$ часу, $O(1)$ пам’яті.

---

## 5. Публічний API та інтерфейси

Усі оголошення містяться в `compiler/tkc_static_analysis/safetifier/state/memory_state.h`:

| Символ | Вид | Сигнатура / поля |
|---|---|---|
| `AllocationId` | Псевдонім типу | `using AllocationId = uint64_t;` |
| `VariableId` | Псевдонім типу | `using VariableId = uint64_t;` |
| `FreeResult` | `enum class` | `FREED`, `UNKNOWN_ALLOCATION`, `DOUBLE_FREE`, `MAYBE_FREED`, `NOT_HEAP`, `UNKNOWN_STATE` |
| `AllocationState` | `enum class` | `LIVE`, `FREED`, `MAYBE_FREED`, `ESCAPED`, `UNKNOWN` |
| `PointerState` | `enum class` | `NULLPTR`, `VALID`, `DANGLING`, `UNKNOWN` |
| `AllocationInfo` | `struct` | `AllocationId id; AllocationState state = LIVE; VariableId owner = 0; bool isHeap = true;` |
| `PointerInfo` | `struct` | `PointerState state = UNKNOWN; std::unordered_set<AllocationId> targets; bool mayBeNull = false;` |
| `MemoryState::createAllocation` | Метод | `AllocationId createAllocation()` |
| `MemoryState::freeAllocation` | Метод | `FreeResult freeAllocation(AllocationId id)` |
| `MemoryState::setNullPointer` | Метод | `void setNullPointer(VariableId variable)` |
| `MemoryState::copyPointer` | Метод | `bool copyPointer(VariableId destination, VariableId source)` |
| `MemoryState::bindPointer` | Метод | `bool bindPointer(VariableId variable, AllocationId allocation)` |
| `MemoryState::getPointerState` | Метод | `PointerState getPointerState(VariableId variable) const` |
| `MemoryState::getPointer` | Метод | `const PointerInfo* getPointer(VariableId variable) const` |

---

## 6. Приклади та сценарії використання

### 6.1 Відстеження псевдонімів і виявлення висячих вказівників

```cpp
MemoryState ms;

// 1. Виділити пам’ять і прив’язати p (VariableId = 10)
AllocationId a1 = ms.createAllocation(); // a1 == 1, LIVE, isHeap == true
ms.bindPointer(10, a1);                  // pointers[10] = {VALID, {1}, false}

// 2. Псевдонім q (VariableId = 11) = p
bool copied = ms.copyPointer(11, 10);    // true; pointers[11] = {VALID, {1}, false}

// 3. Звільнення через a1
FreeResult r1 = ms.freeAllocation(a1);   // FreeResult::FREED; allocations[1].state = FREED
FreeResult r2 = ms.freeAllocation(a1);   // FreeResult::DOUBLE_FREE

// 4. Запит стану обох вказівників p і q
PointerState psP = ms.getPointerState(10); // PointerState::DANGLING
PointerState psQ = ms.getPointerState(11); // PointerState::DANGLING

// Примітка: сирий PointerInfo::state досі VALID!
const PointerInfo* rawQ = ms.getPointer(11); // rawQ->state == PointerState::VALID
```

### 6.2 Захист не-купової / стекової пам’яті

```cpp
MemoryState ms;
AllocationId stackObj = ms.createAllocation();
ms.allocations[stackObj].isHeap = false;
ms.bindPointer(20, stackObj);

FreeResult res = ms.freeAllocation(stackObj); // FreeResult::NOT_HEAP
// allocations[stackObj].state лишається AllocationState::LIVE
```

---

## 7. Обмеження та перевірені дефекти

1. **Пропущено `case AllocationState::UNKNOWN:`** у `getPointerState()`, через що `{LIVE, UNKNOWN}` дає `VALID`, а `{FREED, UNKNOWN}` дає `DANGLING`.
2. **`DANGLING` перевіряється перед `mayBeNull`** у `getPointerState()`, повертаючи `DANGLING` навіть при `mayBeNull == true`.
3. **Застарілий кешований `PointerInfo::state`:** `freeAllocation()` не оновлює `pointers[...].state`, тому код, який читає `PointerInfo::state` напряму (як крок 4 у `analyzeUAF::analyzePointer`), бачить `VALID` замість `DANGLING`.
4. **Немає перевірки переповнення `AllocationId`** у `createAllocation()`.
5. **Немає моделі вмісту пам’яті або полів об’єктів.**
6. **Немає методу пошуку витоків** (переліку живих купових алокацій без активних вказівників).
7. **Різні розширення файлів:** `allocation.cxx` проти `pointer.cpp` і `memory_state_merging.cpp`.
8. **Нуль модульних тестів** у `tests/`.

---

**Пов’язані матеріали:** [Індекс Safetifier](index.md) · [Злиття станів пам’яті](memory-state-merging.md) · [Модель позичання](borrow-model.md) · [Dataflow і розв’язувач SAIR](sair/dataflow-and-solver.md) · [Аналіз UAF SAIR](sair/uaf-analysis.md) · [Перевірені проблеми](../development/verified-issues.md)
