# SAIR — Аналіз потоку даних і розв’язувач нерухомої точки

**Мова:** Українська | [English](../../../en/safetifier/sair/dataflow-and-solver.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_static_analysis/safetifier/sair/cfg/analysis/`

| Файл | Рядків | Основна відповідальність |
|---|---|---|
| `cfg.h` | 96 | Оголошення `cfgBuild` і `dataflowAnalysis` |
| `dataflow/dataflow.cxx` | 327 | Запити обходу CFG (`getSuccessors`, `getPredecessors`, `EntryBlock`, `ExitBlocks`, BFS `getReachableBlocks`, DFS `reversePostOrder`) |
| `dataflow/dataflowstate.cxx` | 196 | Доступ до станів `in`/`out` (`MemoryState`) на блоці, `cloneState` і структурна рівність (`stateEqual`) |
| `dataflow/transferFunctions.cxx` | 490 | `transferInstruction`, `transferBlock` і п’ять окремих невикористовуваних методів `transfer*` |
| `dataflow/solver/solver.hxx` | 27 | Оголошення класу `DataFlowSolver` |
| `dataflow/solver/solver.cxx` | 145 | Ітеративний розв’язувач із робочим списком (`solve`, `mergePredecessors`, `enqueueSuccessors`) |

**Ціль CMake:** `tkc_sftr_sair`  
**Збірний заголовок:** `include/sair.hxx` (експортує `cfg.h` і `solver.hxx`)

Ця підсистема є прямим (forward) рушієм аналізу потоку даних у **SAIR** (*Semantic Analysis for Intermediate Representation*). Вона працює виключно над `cfg::control_flow_graph`, що посилається на `IRFunction`, і поширює абстрактні значення `MemoryState`, визначені в **Safetifier** (`safetifier/state/`). Вона не має жодної залежності від фронтендового AST, лексера, парсера чи `semantic::analyzer`.

---

## 2. Призначення та відповідальність

Підсистема розділяє чотири чіткі алгоритмічні відповідальності:

1. **Рівень запитів до графа (`dataflow.cxx`):**
   - Розв’язувати валідовані ідентифікатори наступників і попередників зі списків ребер.
   - Визначати вхідний і вихідні блоки графа.
   - Обчислювати досяжні блоки (пошук у ширину, BFS) та зворотний постпорядок (пошук у глибину, DFS) для ефективного прямого обходу.

2. **Рівень керування станами (`dataflowstate.cxx`):**
   - Безпечно читати й записувати опціональні вхідні (`in`) та вихідні (`out`) знімки `MemoryState`, що зберігаються у `cfg::control_flow_graph::analysis.blocks`.
   - Клонувати `MemoryState` за значенням, щоб зміни не протікали між блоками.
   - Перевіряти структурну рівність двох станів `MemoryState` для визначення збіжності.

3. **Рівень функцій переходу (`transferFunctions.cxx`):**
   - Обчислювати абстрактний `MemoryState` після однієї інструкції `IRInstruction`.
   - Послідовно застосовувати переходи до всіх інструкцій `BasicBlock`, формуючи вихідний стан блоку.
   - Містить п’ять додаткових окремих функцій переходу (`transferAllocation`, `transferDeallocation`, `transferAssignment`, `transferPointerAssignment`, `transferReference`), які наразі **не** викликаються з `transferInstruction` чи `DataFlowSolver`.

4. **Рівень розв’язувача нерухомої точки (`solver.{hxx,cxx}`):**
   - Керувати прямою хаотичною ітерацією по досяжних базових блоках через FIFO-список `cfg::worklist` із дедуплікацією.
   - Об’єднувати вихідні стани попередників через `MemoryStateMerger::merge`.
   - Утримувати граничну умову вхідного блоку зафіксованою на `initialState`.
   - Повторно додавати наступників до черги щоразу, коли вихідний стан блоку змінюється.

### За що ця підсистема **не** відповідає

- Вона **не** формує діагностик і не класифікує порушення UAF/double-free (це завдання [`analyzeUAF`](uaf-analysis.md)).
- Вона **не** виявляє витоки пам’яті (алокації `LIVE`, що лишилися у вихідних блоках).
- Вона **не** будує вершини й ребра CFG (це завдання [`cfgBuild`](cfg-engine-and-builder.md)).
- Вона **не** змінює `IRFunction` чи будь-яку `IRInstruction`.
- Вона **не** зіставляє імена змінних сирцевого коду з `VariableId` (безпосередньо використовується `IRValue::id` як `VariableId`).

---

## 3. Архітектура

### 3.1 Взаємодія підсистем

```mermaid
flowchart TD
    IR["IRFunction / BasicBlock / IRInstruction\n(compiler/tkc_ir_middleend/ir/ir.hxx)"] --> TB["dataflowAnalysis::transferBlock()"]
    CFG["cfg::control_flow_graph\n(blocks, edges, entry, analysis)"] --> Q["Запити до графа\n(dataflow.cxx)"]
    CFG --> SM["Доступ до станів\n(dataflowstate.cxx)"]
    MS["MemoryState\n(safetifier/state/memory_state.h)"] --> SM
    MS --> TI["transferInstruction()"]
    MSM["MemoryStateMerger::merge()\n(safetifier/state/memory_state_merging.h)"] --> MP["DataFlowSolver::mergePredecessors()"]
    WL["cfg::worklist\n(черга + unordered_set)"] --> SOL["DataFlowSolver::solve()"]

    SOL --> Q
    SOL --> MP
    SOL --> SM
    SOL --> TB
    TB --> TI
    SOL --> ENQ["DataFlowSolver::enqueueSuccessors()"]
    ENQ --> WL
```

### 3.2 Безстановість класів

І `dataflowAnalysis`, і `DataFlowSolver` є **повністю безстановими** класами (не мають полів-членів). Усі методи отримують `graph`, `block`, `instruction` або `MemoryState` явно як параметри. Як наслідок:

- Методи `DataFlowSolver::enqueueSuccessors`, `mergePredecessors` та `solve` щоразу створюють локальний об’єкт `dataflowAnalysis analysis;` на стеку.
- Між послідовними викликами на одному екземплярі не зберігається жодного прихованого стану; усі результати аналізу записуються виключно у `graph.analysis.blocks`.

### 3.3 Зберігання результатів аналізу всередині CFG

```cpp
// У sair/cfg/engine/cfg.hxx
namespace cfg {
    struct block_memory_state {
        std::optional<MemoryState> in;
        std::optional<MemoryState> out;
    };

    struct analysis_state {
        std::unordered_map<blockId, block_memory_state> blocks;
    };
}
```

Ключові інваріанти володіння:
- `graph.analysis.blocks` володіє кожним збереженим знімком `MemoryState` за значенням.
- `DataFlowSolver::solve()` на початку безумовно викликає `graph.analysis.blocks.clear()`, знищуючи попередні результати.
- Вхідний блок `entry` завжди отримує `in = initialState` на кожній ітерації його обробки.
- Не-вхідні блоки отримують `in = mergePredecessors(graph, current)` перед функцією переходу.
- Недосяжні блоки **ніколи не вставляються** у `graph.analysis.blocks`.

### 3.4 Потік керування прямого розв’язувача нерухомої точки

```mermaid
flowchart TD
    START(["solve(graph, initialState)"]) --> EMPTY{"graph.blocks.empty()?"}
    EMPTY -- Так --> ERR1["throw logic_error:\n'DataFlow: empty CFG'"]
    EMPTY -- Ні --> ENT["entry = EntryBlock(graph)"]
    ENT --> CLR["graph.analysis.blocks.clear()"]
    CLR --> RPO["order = reversePostOrder(graph, entry)"]
    RPO --> INITIN["setEntryState(graph, entry, initialState)"]
    INITIN --> SEED["додати всі id з order у worklist"]
    SEED --> LOOP{"!worklist.empty()?"}
    LOOP -- Ні --> DONE(["повернення (нерухома точка)"])
    LOOP -- Так --> POP["current = worklist.pop()"]
    POP --> ISENT{"current == entry?"}
    ISENT -- Так --> IN_INIT["newIn = initialState"]
    ISENT -- Ні --> IN_MRG["newIn = mergePredecessors(graph, current)"]
    IN_INIT --> OLD["oldOut = blocks[current].out.value_or(MemoryState{})"]
    IN_MRG --> OLD
    OLD --> SETIN["setEntryState(graph, current, newIn)"]
    SETIN --> FIND{"знайти блок з id == current"}
    FIND -- Не знайдено --> ERR2["throw logic_error:\n'DataFlow: block missing'"]
    FIND -- Знайдено --> XFER["newOut = transferBlock(graph, *blockIt, newIn)"]
    XFER --> EQ{"stateEqual(oldOut, newOut)?"}
    EQ -- Так --> LOOP
    EQ -- Ні --> SETOUT["setExitState(graph, current, newOut)"]
    SETOUT --> ENQ["enqueueSuccessors(graph, current, worklist)"]
    ENQ --> LOOP
```

---

## 4. Внутрішня реалізація

### 4.1 Запити до графа (`dataflow/dataflow.cxx`)

#### 4.1.1 `getSuccessors(graph, id)` і `getPredecessors(graph, id)`

Обидва методи симетричні та виконують захисну перевірку цілісності на кожному виклику:

1. **Перевірка існування блоку:** `std::find_if` по `graph.blocks` за `block.id == id`. Кидає `std::out_of_range("CFG: block ID does not exist")` у разі відсутності.
2. **Обхід списку ребер:** перебирає `blockIt->successors` (або `predecessors`), які містять `cfg::edgeId`.
3. **Пошук ребра:** `std::find_if` по `graph.edges` за `edge.id == edgeId`. Кидає `std::logic_error("CFG: successor edge does not exist")` (або `"CFG: predecessor edge does not exist"`).
4. **Узгодженість початку/кінця:**
   - `getSuccessors` вимагає `currentEdge.from == id`, інакше кидає `std::logic_error("CFG: invalid successor edge origin")`.
   - `getPredecessors` вимагає `currentEdge.to == id`, інакше кидає `std::logic_error("CFG: invalid predecessor edge destination")`.
5. **Перевірка існування протилежного кінця:** повторний `std::find_if` по `graph.blocks` для `currentEdge.to` (або `currentEdge.from`). Кидає `std::logic_error("CFG: edge points to nonexistent block")` (або `"CFG: edge comes from nonexistent block"`).
6. **Дедуплікація зі збереженням порядку першої появи:** використовує `std::unordered_set<cfg::blockId> visited`, додаючи сусіда у `result` лише коли `visited.insert(neighbor).second == true`.

**Крайній випадок:** якщо обидва ребра `TRUE_BRANCH` і `FALSE_BRANCH` ведуть до одного й того самого блоку (наприклад, порожня гілка `if`), `getSuccessors` повертає цей блок лише один раз.

**Складність:** нехай $V = |\text{blocks}|$, $E = |\text{edges}|$, а $d(u)$ — степінь вершини $u$. Кожен виклик виконує один пошук $O(V)$ плюс $d(u)$ пар лінійних сканувань $O(E) + O(V)$, тобто **$O(V + d(u) \cdot (V + E))$** часу та **$O(d(u))$** пам’яті.

#### 4.1.2 `EntryBlock(graph)` і `ExitBlocks(graph)`

- `EntryBlock(graph)`:
  - Кидає `std::logic_error("CFG: cannot get entry block from empty graph")`, якщо `graph.blocks.empty()`.
  - Шукає `block.id == graph.entry`. Кидає `std::logic_error("CFG: entry block ID does not exist")` у разі відсутності.
  - Повертає `entryIt->id`.
  - Складність: $O(V)$.
- `ExitBlocks(graph)`:
  - Кидає `std::logic_error("CFG: cannot get exit blocks from empty graph")`, якщо `graph.blocks.empty()`.
  - Додає всі `block.id`, у яких `block.successors.empty()`.
  - **Крайній випадок:** нескінченний цикл без `RET` повертає порожній вектор (не виняток). Недосяжні блоки з `RET` **включаються**, бо досяжність не перевіряється.
  - Складність: $O(V)$.

#### 4.1.3 `getReachableBlocks(graph, entry)` (BFS)

```text
Вхід:  graph (control_flow_graph), entry (blockId)
Вихід: reachable (vector<blockId> у порядку виявлення BFS)

1. Перевірити існування entry у graph.blocks; інакше throw std::out_of_range("CFG: entry block does not exist")
2. visited = { entry }
3. queue   = [ entry ]
4. reachable = []
5. поки queue не порожня:
6.     current = queue.pop_front()
7.     reachable.append(current)
8.     для кожного successor у getSuccessors(graph, current):
9.         якщо successor не в visited:
10.            visited.insert(successor)
11.            queue.push_back(successor)
12. повернути reachable
```

**Інваріанти:**
- Кожна вершина трапляється у `reachable` щонайбільше один раз.
- Вершина додається до `visited` у момент вставки в чергу, а не під час виймання, що унеможливлює дублікати в черзі.
- Порядок відповідає зростанню незваженої відстані від `entry`.

#### 4.1.4 `reversePostOrder(graph, entry)` (DFS)

```text
Вхід:  graph (control_flow_graph), entry (blockId)
Вихід: order (vector<blockId> у зворотному постпорядку від entry)

1. Перевірити існування entry у graph.blocks; інакше throw std::out_of_range("CFG: entry block does not exist")
2. visited   = {}
3. postOrder = []
4. функція visit(current):
5.     якщо visited.insert(current).second == false:
6.         return
7.     для кожного successor у getSuccessors(graph, current):
8.         visit(successor)
9.     postOrder.append(current)
10. visit(entry)
11. reverse(postOrder)
12. повернути postOrder
```

**Навіщо потрібен RPO:** на ациклічних CFG кожен попередник блоку `b` іде раніше за `b` у RPO, тому одного прямого проходу `DataFlowSolver` достатньо для нерухомої точки. На циклічних CFG RPO ставить заголовки циклів перед їхніми тілами, зменшуючи кількість повторних ітерацій.

**Крайній випадок:** дуже глибокий лінійний CFG може переповнити стек викликів C++, оскільки `visit` реалізовано рекурсивно.

**Складність (і BFS, і RPO):** підсумовування вартості `getSuccessors` по всіх досяжних вершинах дає **$O(V^2 + E \cdot (V + E))$** часу в найгіршому випадку та **$O(V)$** додаткової пам’яті.

---

### 4.2 Доступ до станів і рівність (`dataflow/dataflowstate.cxx`)

#### 4.2.1 Аксесори

| Метод | Немає `block.id` у `graph.blocks` | Немає `block.id` у `analysis.blocks` | Порожній `std::optional<MemoryState>` | Дія |
|---|---|---|---|---|
| `getEntryState(graph, id)` | `out_of_range("CFG: block ID does not exist")` | `logic_error("Dataflow: block state does not exist")` | `logic_error("Dataflow: entry state is not initialized")` | Повертає копію `*stateIt->second.in` |
| `getExitState(graph, id)` | `out_of_range("CFG: block ID does not exist")` | `logic_error("Dataflow: block state does not exist")` | `logic_error("Dataflow: exit state is not initialized")` | Повертає копію `*stateIt->second.out` |
| `setEntryState(graph, id, state)` | `out_of_range("CFG: block ID does not exist")` | Створює запис за замовчуванням | Перезаписує | Присвоює `blockState.in = cloneState(state)` |
| `setExitState(graph, id, state)` | `out_of_range("CFG: block ID does not exist")` | Створює запис за замовчуванням | Перезаписує | Присвоює `graph.analysis.blocks[id].out = cloneState(state)` |

#### 4.2.2 `cloneState(const MemoryState& state)`

Просто повертає `MemoryState(state)` (стандартне глибоке копіювання `allocations`, `pointers`, кожної множини `targets` та `nextAllocationId`). Складність: $O(A + P + \sum |targets|)$.

#### 4.2.3 `stateEqual(const MemoryState& state1, const MemoryState& state2)`

Точний алгоритм структурного порівняння:

```text
function stateEqual(s1, s2):
    if s1.nextAllocationId != s2.nextAllocationId: return false
    if s1.allocations.size() != s2.allocations.size(): return false
    for (id, a1) in s1.allocations:
        a2 = s2.allocations.find(id)
        if a2 == end: return false
        if a1.id != a2.id or a1.state != a2.state
           or a1.owner != a2.owner or a1.isHeap != a2.isHeap:
            return false
    if s1.pointers.size() != s2.pointers.size(): return false
    for (var, p1) in s1.pointers:
        p2 = s2.pointers.find(var)
        if p2 == end: return false
        if p1.state != p2.state or p1.mayBeNull != p2.mayBeNull
           or p1.targets != p2.targets:
            return false
    return true
```

**Важливий нюанс:** порівняння `nextAllocationId` означає, що два стани з однаковими записами в `allocations` і `pointers` вважаються **різними**, якщо один викликав `createAllocation()` більше разів (це критично впливає на збіжність циклів — див. §4.6).

**Складність:** у середньому $O(A + P + \sum |targets|)$ часу, $O(1)$ додаткової пам’яті.

---

### 4.3 Основні функції переходу (`dataflow/transferFunctions.cxx`)

#### 4.3.1 `transferBlock(graph, block, state)`

1. Перевіряє `graph.function != nullptr`; інакше кидає `std::logic_error("Dataflow: CFG has no associated IR function")`.
2. Перевіряє наявність `block.id` у `graph.blocks`; інакше кидає `std::out_of_range("Dataflow: basic block does not exist in CFG")`.
3. Перевіряє `block.id < graph.function->blocks.size()`; інакше кидає `std::out_of_range("Dataflow: CFG block ID has no corresponding IR block")`.
4. Клонує `state` у `currentState`.
5. Послідовно обходить усі `IRInstruction` у `graph.function->blocks[block.id].instructions`, оновлюючи `currentState = transferInstruction(instruction, currentState)`.
6. Повертає `currentState`.

**Примітка про продуктивність:** кожен виклик у циклі копіює весь `currentState` за значенням (`MemoryState nextState = state;`), тому блок із $k$ інструкціями виконує $k + 1$ повних копіювань `MemoryState`.

#### 4.3.2 `transferInstruction(instruction, state)` — повна матриця опкодів

| `IRcode` | Перевірена передумова | Зміна стану `nextState` | Примітки / крайні випадки |
|---|---|---|---|
| `ALLOC` | `result.has_value() && result->type == PTR && operands.size() == 1` | `id = createAllocation()`; `bindPointer(result->id, id)`; `allocations[id].owner = result->id` | **Не** перевіряє цілочисельність `operands[0]`; мовчки стає no-op при порушенні умови |
| `FREE` | `operands.size() == 1 && operands[0].type == PTR` | Бере `pointer = getPointer(operands[0].id)`: якщо null, `state == NULLPTR` або `targets.empty()` → no-op. Якщо `targets.size() == 1 && state == VALID && !mayBeNull` → викликає `freeAllocation(*targets.begin())`. Інакше переводить кожну `LIVE`-алокацію у `targets` у стан `MAYBE_FREED`. | Ігнорує значення `FreeResult` (double-free / not-heap / escaped тут мовчки відкидаються) |
| `LOAD` | `result.has_value() && result->type == PTR` | `pointers.insert_or_assign(result->id, PointerInfo{})` | Скидає завантажений вказівник до `{UNKNOWN, {}, false}`, оскільки вміст пам’яті не моделюється |
| `CALL` | `result.has_value() && result->type == PTR` | `pointers.insert_or_assign(result->id, PointerInfo{})` | Повернутий вказівник невідомий; **передані аргументи-вказівники НЕ позначаються як `ESCAPED` чи інвалідовані!** |
| `ADD`, `SUB`, `MUL`, `DIV` | *(немає)* | No-op | Арифметика не змінює стан купи |
| `STORE` | *(немає)* | No-op | Запис вказівника в пам’ять **не** відстежує псевдоніми та вміст комірок |
| `RET` | *(немає)* | No-op | Термінатори не змінюють стан |
| `JMP`, `BR` | *(немає)* | No-op | Переходи обробляються у `DataFlowSolver` |
| `CONST` | *(немає)* | No-op | Константний null-вказівник не відстежується |

#### 4.3.3 Точна таблиця рішень гілки `FREE` у `transferInstruction`

| `pointer` існує? | `pointer->state` | `targets.size()` | `mayBeNull` | Ефект на `allocations` |
|---|---|---|---|---|
| Ні | — | — | — | No-op |
| Так | `NULLPTR` | будь-який | будь-який | No-op |
| Так | будь-який != `NULLPTR` | `0` | будь-який | No-op |
| Так | `VALID` | `1` | `false` | Викликає `freeAllocation(id)` (`LIVE → FREED`, `owner = 0`; `FREED/MAYBE_FREED/ESCAPED` без змін) |
| Так | `VALID` | `1` | `true` | `LIVE → MAYBE_FREED` (не-`LIVE` без змін) |
| Так | `DANGLING` / `UNKNOWN` | `1` | будь-який | `LIVE → MAYBE_FREED` (не-`LIVE` без змін) |
| Так | будь-який != `NULLPTR` | `≥ 2` | будь-який | Для кожного `id` у `targets`: якщо `allocations[id].state == LIVE`, переводить у `MAYBE_FREED` |

---

### 4.4 Окремі невикористовувані допоміжні методи (`dataflow/transferFunctions.cxx`)

У `dataflowAnalysis` (`cfg.h` і `transferFunctions.cxx`) реалізовано ще п’ять публічних методів. **Жоден із них ніде не викликається в репозиторії** (ні з `transferInstruction`, ні з `DataFlowSolver`). Контриб’юторам не слід припускати, що їхня логіка активна під час аналізу.

#### 4.4.1 `transferAllocation(instruction, state)` (рядки 207–238)

- Одразу клонує `state`.
- Перевіряє: `opcode == ALLOC`, `result.has_value()`, `result->type == PTR`.
- **Відмінність від `transferInstruction`:** **не** перевіряє `instruction.operands.size() == 1`.
- Викликає `createAllocation()`, перевіряє успіх `bindPointer(result.id, allocationId)` і встановлює `allocation->second.owner = result.id`.

#### 4.4.2 `transferDeallocation(instruction, state)` (рядки 242–324)

- Перевіряє: `opcode == FREE`, `operands.size() == 1`, `operands[0].type == PTR`.
- Шукає `pointer = state.getPointer(pointerID)` (звертається до вихідного `state`, а не `newState`).
- Якщо `!pointer`, або (`pointer->state == NULLPTR && pointer->targets.empty()`), або `pointer->targets.empty()` → повертає `newState`.
- Якщо `targets.size() == 1`:
  - Якщо `pointer->mayBeNull`: переводить `LIVE → MAYBE_FREED` і повертає стан.
  - Інакше: викликає `newState.freeAllocation(allocationID)` (незалежно від того, чи `pointer->state == VALID`, `DANGLING` або `UNKNOWN`!).
- Якщо `targets.size() > 1`: переводить кожну `LIVE`-ціль у `MAYBE_FREED`.
- **Відмінність від `transferInstruction`:**
  - Перевіряє `pointer->state == NULLPTR && pointer->targets.empty()`, а не просто `pointer->state == NULLPTR`.
  - При `targets.size() == 1 && !mayBeNull` викликає `freeAllocation()` навіть коли `pointer->state == UNKNOWN`.

#### 4.4.3 `transferAssignment(instruction, state)` (рядки 327–365)

- Перевіряє: `opcode == STORE`, `operands.size() == 2`, `operands[0].type == PTR`, `operands[1].type == PTR`.
- Трактує `operands[0]` як `destinationID`, а `operands[1]` як `sourceID`.
- Самоприсвоєння (`dst == src`) — no-op.
- Видаляє застарілий `newState.pointers[destinationID]`, потім викликає `newState.copyPointer(destinationID, sourceID)`.
- **Крайній випадок:** у `IRBuilder::emitStore(address, value)` перший операнд `operands[0]` є **адресою пам’яті**, у яку записується значення, а не ID змінної-вказівника. Якщо `sourceID` не відстежується, `pointers.erase(destinationID)` усе одно виконується, стираючи попередній стан без запису `UNKNOWN`.

#### 4.4.4 `transferPointerAssignment(instruction, state)` (рядки 368–423)

- **Не** перевіряє `instruction.opcode`.
- Вимагає `result.has_value()`, `result->type == PTR`, `operands.size() == 1`, `operands[0].type == PTR`.
- Самоприсвоєння (`dst == src`) — no-op.
- Викликає `newState.copyPointer(dst, src)`. Якщо повертає `false` (`src` не відстежується), вставляє `PointerInfo{state = UNKNOWN}` під ключем `dst`.

#### 4.4.5 `transferReference(instruction, state)` (рядки 426–478)

- **Повністю ідентична логіка** до `transferPointerAssignment` (відрізняється лише назва локальної змінної: `unknownReference` замість `unknownPointer`).

---

### 4.5 Допоміжні методи розв’язувача (`dataflow/solver/solver.cxx`)

#### 4.5.1 `enqueueSuccessors(graph, block, worklist)`

Створює тимчасовий `dataflowAnalysis`, викликає `getSuccessors(graph, block)` і додає кожного наступника до `worklist` (який відкидає дублікати через `inQueue`).

#### 4.5.2 `mergePredecessors(graph, block)`

```text
function mergePredecessors(graph, block):
    states = []
    for pred in dataflowAnalysis().getPredecessors(graph, block):
        it = graph.analysis.blocks.find(pred)
        if it == end or not it.second.out.has_value():
            continue
        states.append(*it.second.out)
    if states is empty:
        return MemoryState{}
    return MemoryStateMerger::merge(states)
```

**Важливий крайній випадок:** попередники без сформованого `out` мовчки пропускаються, а не трактуються як дно ($\bot$). На ациклічних графах у порядку RPO це зазвичай безпечно, але в поєднанні з дефектом порожнього вихідного стану може спотворити результат.

---

### 4.6 Конкретні траси виконання

#### Траса A — Ромбоподібний CFG, що сходиться (коректне завершення)

Припустимо, функція має 4 блоки:
- `B0`: `%sz = CONST 8; %p = ALLOC %sz; BR %c, B1, B2`
- `B1`: `FREE %p; JMP B3`
- `B2`: `JMP B3`
- `B3`: `RET`

| Крок | Вийнятий блок | `newIn` | `oldOut` | `newOut` | `stateEqual`? | Дія |
|---|---|---|---|---|---|---|
| 1 | `B0` | `{}` | `{}` | `alloc[1]=LIVE(owner=1), ptr[1]={VALID,{1}}, next=2` | `false` | Запис `B0.out`; додати `B1, B2` |
| 2 | `B1` | `alloc[1]=LIVE, ptr[1]=VALID` | `{}` | `alloc[1]=FREED(owner=0), ptr[1]={VALID,{1}}, next=2` | `false` | Запис `B1.out`; додати `B3` |
| 3 | `B2` | `alloc[1]=LIVE, ptr[1]=VALID` | `{}` | `alloc[1]=LIVE(owner=1), ptr[1]={VALID,{1}}, next=2` | `false` | Запис `B2.out`; додати `B3` |
| 4 | `B3` | `merge(B1.out, B2.out)` → `alloc[1]=MAYBE_FREED(owner=0), ptr[1]={VALID,{1}}, next=2` | `{}` | як `newIn` | `false` | Запис `B3.out`; наступників немає |

Результат на вході `B3.in`: `allocations[1].state == MAYBE_FREED`, що точно відображає невизначеність між гілками! Зверніть увагу, що `pointers[1].state` лишається `VALID` у `B1.out` і `B3.in`, тоді як `getPointerState(1)` повертає `DANGLING` у `B1.out` та `UNKNOWN` у `B3.in`.

#### Траса B — Цикл з `ALLOC` (перевірена незбіжність!)

Припустимо:
- `B0`: `JMP B1`
- `B1`: `%p = ALLOC %sz; BR %c, B1, B2`
- `B2`: `RET`

| Ітерація | Вийнято | `newIn.nextAllocationId` | `newOut.nextAllocationId` | Розмір `newOut.allocations` | `stateEqual(oldOut, newOut)` |
|---|---|---|---|---|---|
| 1 | `B1` | `1` (із `B0`, де не було `out`!) | `2` | `1` (`alloc[1]=LIVE`) | `false` → додати `B1, B2` |
| 2 | `B1` | `2` (із `B1.out`) | `3` | `2` (`alloc[1], alloc[2]`) | `false` → додати `B1, B2` |
| 3 | `B1` | `3` | `4` | `3` | `false` → додати `B1, B2` |
| $k$ | `B1` | $k$ | $k+1$ | $k$ | **`false` назавжди → нескінченний цикл / OOM!** |

Оскільки алокації **не** прив’язані до статичного місця (allocation site), а щоразу викликають `createAllocation()` зі збільшенням `nextAllocationId`, `DataFlowSolver::solve()` розходиться на будь-якому досяжному циклі з `ALLOC`.

#### Траса C — Дефект порожнього вихідного блоку

Припустимо, `B0` містить лише `JMP B1`, а `B1` — лише `RET`.
1. `solve()` записує `B0.in = MemoryState{}` і додає `B0, B1` у чергу.
2. Виймається `B0`: `newIn = MemoryState{}`, `oldOut = blocks[B0].out.value_or(MemoryState{}) = MemoryState{}`, `newOut = MemoryState{}`.
3. `stateEqual(oldOut, newOut)` повертає **`true`**.
4. `setExitState(graph, B0, newOut)` **пропускається** → `graph.analysis.blocks[B0].out` лишається `std::nullopt`!
5. Подальший виклик `dataflowAnalysis::getExitState(graph, B0)` кине `std::logic_error("Dataflow: exit state is not initialized")`.

---

## 5. Публічний API та інтерфейси

### 5.1 `class dataflowAnalysis` (`safetifier/sair/cfg/analysis/cfg.h`)

| Метод | Сигнатура | Винятки |
|---|---|---|
| `getSuccessors` | `std::vector<cfg::blockId> getSuccessors(const cfg::control_flow_graph&, cfg::blockId)` | `out_of_range`, `logic_error` |
| `getPredecessors` | `std::vector<cfg::blockId> getPredecessors(const cfg::control_flow_graph&, cfg::blockId)` | `out_of_range`, `logic_error` |
| `EntryBlock` | `cfg::blockId EntryBlock(const cfg::control_flow_graph&)` | `logic_error` |
| `ExitBlocks` | `std::vector<cfg::blockId> ExitBlocks(const cfg::control_flow_graph&)` | `logic_error` |
| `getReachableBlocks` | `std::vector<cfg::blockId> getReachableBlocks(const cfg::control_flow_graph&, cfg::blockId entry)` | `out_of_range`, `logic_error` |
| `reversePostOrder` | `std::vector<cfg::blockId> reversePostOrder(const cfg::control_flow_graph&, cfg::blockId entry)` | `out_of_range`, `logic_error` |
| `getEntryState` | `MemoryState getEntryState(const cfg::control_flow_graph&, cfg::blockId)` | `out_of_range`, `logic_error` |
| `getExitState` | `MemoryState getExitState(const cfg::control_flow_graph&, cfg::blockId)` | `out_of_range`, `logic_error` |
| `setEntryState` | `void setEntryState(cfg::control_flow_graph&, cfg::blockId, const MemoryState&)` | `out_of_range` |
| `setExitState` | `void setExitState(cfg::control_flow_graph&, cfg::blockId, const MemoryState&)` | `out_of_range` |
| `cloneState` | `MemoryState cloneState(const MemoryState&)` | — |
| `stateEqual` | `bool stateEqual(const MemoryState&, const MemoryState&)` | — |
| `transferInstruction` | `MemoryState transferInstruction(const IRInstruction&, const MemoryState&)` | — |
| `transferBlock` | `MemoryState transferBlock(const cfg::control_flow_graph&, const cfg::basic_block&, const MemoryState&)` | `logic_error`, `out_of_range` |
| `transferAllocation` | `MemoryState transferAllocation(const IRInstruction&, const MemoryState&)` | *(не використовується)* |
| `transferDeallocation` | `MemoryState transferDeallocation(const IRInstruction&, const MemoryState&)` | *(не використовується)* |
| `transferAssignment` | `MemoryState transferAssignment(const IRInstruction&, const MemoryState&)` | *(не використовується)* |
| `transferPointerAssignment` | `MemoryState transferPointerAssignment(const IRInstruction&, const MemoryState&)` | *(не використовується)* |
| `transferReference` | `MemoryState transferReference(const IRInstruction&, const MemoryState&)` | *(не використовується)* |

### 5.2 `class DataFlowSolver` (`safetifier/sair/cfg/analysis/dataflow/solver/solver.hxx`)

| Метод | Видимість | Сигнатура | Винятки |
|---|---|---|---|
| `solve` | `public` | `void solve(cfg::control_flow_graph& graph, const MemoryState& initialState)` | `logic_error`, `out_of_range` |
| `mergePredecessors` | `private` | `MemoryState mergePredecessors(const cfg::control_flow_graph& graph, cfg::blockId block)` | `out_of_range`, `logic_error` |
| `enqueueSuccessors` | `private` | `void enqueueSuccessors(const cfg::control_flow_graph& graph, cfg::blockId block, cfg::worklist& worklist)` | `out_of_range`, `logic_error` |

---

## 6. Приклади та сценарії використання

```cpp
// Концептуальне використання (потребує виправлення CMake/#include та дублікатів worklist у cfg.hxx)
IRModule module;
IRBuilder builder(module);
IRFunction* fn = builder.createFunction("diamond");
fn->returnType = IRType::VOID;

uint32_t bThen = builder.createBlock(); // 1
uint32_t bElse = builder.createBlock(); // 2
uint32_t bExit = builder.createBlock(); // 3

builder.setInsertPoint(0);
IRValue cond = builder.emitconst(int32_t{1}, IRType::I32);
IRValue size = builder.emitconst(int64_t{8}, IRType::I64);
IRValue p    = builder.emitAlloc(size);
builder.emitBranch(cond, bThen, bElse);

builder.setInsertPoint(bThen);
builder.emitFree(p);
builder.emitJump(bExit);

builder.setInsertPoint(bElse);
builder.emitJump(bExit);

builder.setInsertPoint(bExit);
builder.emitReturn();

cfgBuild cfgBuilder;
cfg::control_flow_graph graph = cfgBuilder.build(fn);

DataFlowSolver solver;
solver.solve(graph, MemoryState{});

dataflowAnalysis df;
MemoryState joinIn = df.getEntryState(graph, bExit);
// Для p.id у joinIn.allocations стан == AllocationState::MAYBE_FREED
```

---

## 7. Обмеження та перевірені дефекти

1. **Блокери збирання:** `dataflow.cxx`, `dataflowstate.cxx`, `transferFunctions.cxx` і `solver.cxx` підключають `"safetifier/cfg/analysis/cfg.h"` (або `.../solver/solver.hxx`) замість `"safetifier/sair/cfg/analysis/..."`. Див. [Система збирання](../../development/build-system.md).
2. **Незбіжність на циклах з `ALLOC`:** монотонне зростання `nextAllocationId` заважає зупинці `DataFlowSolver::solve()`.
3. **Порожній вихідний стан не записується:** `oldOut` бере `MemoryState{}`, тому блоки з порожнім `newOut` не викликають `setExitState`, і `getExitState()` кидає виняток.
4. **Немає відстеження псевдонімів / вмісту пам’яті:** `STORE` є no-op у `transferInstruction`, а `LOAD`/`CALL` скидають результат до `UNKNOWN`.
5. **Немає escape-аналізу на `CALL`:** аргументи-вказівники не позначаються як `ESCAPED` і не інвалідуються.
6. **П’ять непідключених методів `transfer*`:** `transferAllocation`, `transferDeallocation`, `transferAssignment`, `transferPointerAssignment` і `transferReference` ніколи не викликаються.
7. **Колізія ID алокацій між гілками:** дві незалежні гілки з `ALLOC` від однакового `nextAllocationId` отримують однаковий `AllocationId` і зливаються в один запис.
8. **Понадквадратична вартість запитів до графа:** лінійні сканування у `getSuccessors`/`getPredecessors` дають $O(V^2 + E(V + E))$.
9. **Ризик переповнення стеку:** `reversePostOrder()` використовує рекурсивний DFS.
10. **Багаторазові глибокі копії:** `transferBlock()` копіює весь `MemoryState` на кожній інструкції.
11. **Немає модульних тестів:** у `tests/` відсутні тести для `dataflowAnalysis` і `DataFlowSolver`.
12. **Зайвий `#include` у `dataflowstate.cxx`:** підключено `"safetifier/state/memory_state_merging.h"`, хоча `MemoryStateMerger` не використовується.

---

**Пов’язані матеріали:** [Індекс SAIR](index.md) · [Рушій CFG і побудовник](cfg-engine-and-builder.md) · [Модель стану пам’яті](../memory-state.md) · [Злиття станів пам’яті](../memory-state-merging.md) · [Аналіз UAF](uaf-analysis.md) · [Перевірені проблеми](../../development/verified-issues.md)
