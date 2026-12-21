# SAIR — Аналіз Use-After-Free (UAF)

**Мова:** Українська | [English](../../../en/safetifier/sair/uaf-analysis.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_static_analysis/safetifier/sair/analyses/uaf/`

| Файл | Рядків | Відповідальність |
|---|---|---|
| `uaf_state.h` | 27 | `UAFResult`, `FreeInfo`, `UAFDiagnostic` |
| `uaf_methods.h` | 49 | Оголошення `class analyzeUAF` та приватний enum `messtype` |
| `uaf.cpp` | 447 | Реалізації `getAllocationState`, `checkDereference`, `checkPointerUse`, `resolvePointer`, `analyzePointer`, `analyzeInstruction`, `analyzeReturn`, `analyzeFree`, `analyzeCall` |
| `../CMakeLists.txt` | 9 | Визначає `tkc_sftr_uaf_analysis` (наразі **недосяжна** з кореневого CMake, бо у `sair/CMakeLists.txt` немає `add_subdirectory(analyses)`) |

**Збірний заголовок:** `include/sair.hxx` (включає `uaf_methods.h` і `uaf_state.h`)

`analyzeUAF` — єдиний реалізований споживач перевірки безпеки у `sair/analyses/`. Він класифікує окремі операції IR (`LOAD`, `STORE`, `CALL`, `RET`, `FREE`) і запити до вказівників на основі `MemoryState` із Safetifier.

---

## 2. Призначення та відповідальність

- Класифікувати операції над вказівниками у п’ять станів результату: `SAFE`, `USE_AFTER_FREE`, `DOUBLE_FREE`, `POSSIBLE_UAF` та `UNKNOWN`.
- Повторно використовувати `MemoryState`, `PointerInfo` та `AllocationInfo` із `safetifier/state/` без створення паралельної моделі пам’яті.
- Надавати два стилі API (наразі змішані в одному класі):
  1. **Станові запити**, що читають поле `MemoryState& memory` (`getAllocationState`, `checkDereference`, `checkPointerUse`, `resolvePointer`).
  2. **Безстанові перевірки IR**, що приймають явний параметр `const MemoryState& state` (`analyzeInstruction`, `analyzeFree`, `analyzeCall`, `analyzeReturn` та приватний `analyzePointer`).

### За що `analyzeUAF` **не** відповідає

- Він **не** виявляє витоки пам’яті (немає перевірки алокацій `LIVE` у вихідних блоках).
- Він **не** обходить CFG і не запускає `DataFlowSolver`.
- Він **не** створює і не повертає `UAFDiagnostic` або `FreeInfo`.
- Він **не** інтегрується з `tkc_diagnostics` і не виводить повідомлень про помилки (попри `#include <iostream>` у `uaf.cpp`).
- Він **не** обробляє `ALLOC` окремо та не виділяє розіменування `nullptr` в окрему категорію помилок (`NULLPTR` у кількох методах повертає `SAFE`!).

---

## 3. Архітектура

### 3.1 Зв’язки класів і структур даних

```mermaid
classDiagram
    class UAFResult {
        <<enumeration>>
        SAFE
        USE_AFTER_FREE
        DOUBLE_FREE
        POSSIBLE_UAF
        UNKNOWN
    }
    class FreeInfo {
        +cfg::blockId block
    }
    class UAFDiagnostic {
        +UAFResult result
        +VariableId pointer
        +AllocationId allocation
        +cfg::blockId block
    }
    class analyzeUAF {
        -MemoryState& memory
        -analyzePointer(VariableId id, const MemoryState& state) UAFResult
        +analyzeUAF(MemoryState& memory)
        +getAllocationState(AllocationId id) AllocationState
        +checkDereference(VariableId id) bool
        +checkPointerUse(VariableId id) bool
        +resolvePointer(VariableId id) optional~AllocationId~
        +analyzeInstruction(const IRInstruction&, const MemoryState&) UAFResult
        +analyzeFree(VariableId id, const MemoryState&) UAFResult
        +analyzeCall(const IRInstruction&, const MemoryState&) vector~UAFResult~
        +analyzeReturn(const IRInstruction&, const MemoryState&) UAFResult
    }
    analyzeUAF --> MemoryState : посилання без володіння
    analyzeUAF ..> IRInstruction : аналізує
    analyzeUAF ..> UAFResult : повертає
    UAFDiagnostic *-- UAFResult
```

### 3.2 Інваріанти володіння та часу життя

- `analyzeUAF::memory` — **змінюване посилання без володіння**, що ініціалізується через `explicit analyzeUAF(MemoryState& memory)`. Переданий `MemoryState` має жити довше за екземпляр `analyzeUAF`.
- Усі методи, крім `checkDereference` і `checkPointerUse`, позначені як `const`, однак ці два методи також виконують лише читання.
- Зверніть увагу на непослідовність між `this->memory` і явним параметром `state`: `analyzeInstruction(inst, otherState)` аналізує `otherState`, а `checkDereference(id)` на тому ж об’єкті — `this->memory`.

### 3.3 Потік диспетчеризації в `analyzeInstruction`

```mermaid
flowchart TD
    IN(["analyzeInstruction(instruction, state)"]) --> SW{"instruction.opcode"}
    SW -- LOAD --> LD{"operands.size() == 1\nі operands[0].type == PTR?"}
    LD -- Ні --> RET_U1["return UNKNOWN"]
    LD -- Так --> RET_P1["return analyzePointer(operands[0].id, state)"]

    SW -- STORE --> ST{"operands.size() != 2\nабо operands[0].type != PTR?"}
    ST -- Так --> RET_U2["return UNKNOWN\n(analyzePointer тут НЕДОСЯЖНИЙ!)"]
    ST -- Ні --> UB["ВИХІД ЗА КІНЕЦЬ ФУНКЦІЇ\n(Невизначена поведінка / UB!)"]

    SW -- CALL --> CL["для operand у operands:\n  якщо operand.type != PTR:\n    continue\n    (return UNKNOWN НЕДОСЯЖНИЙ!)"]
    CL --> RET_S1["завжди повертає SAFE!"]

    SW -- default --> RET_S2["return SAFE"]
```

---

## 4. Внутрішня реалізація

### 4.1 Станові запити (читання `this->memory`)

#### 4.1.1 `getAllocationState(id)` (`uaf.cpp:7–60`)

**Невідповідність сигнатури:** в `uaf_methods.h` оголошено `AllocationState getAllocationState(AllocationId id) const;`, а в `uaf.cpp` визначено як `AllocationState analyzeUAF::getAllocationState(VariableId id) const`. Оскільки обидва типи є псевдонімами `uint64_t`, компілятор пропускає розбіжність, однак метод викликає `memory.getPointer(id)` і фактично очікує **`VariableId` вказівника**, а **не** `AllocationId`!

Алгоритм:
```text
function getAllocationState(variableId):
    pointer = memory.getPointer(variableId)
    if pointer == null or pointer.targets is empty: return UNKNOWN
    if pointer.mayBeNull:                           return UNKNOWN
    hasLive = hasFreed = hasMaybeFreed = false
    for allocId in pointer.targets:
        if allocId not in memory.allocations:       return UNKNOWN
        switch memory.allocations[allocId].state:
            LIVE:        hasLive = true
            FREED:       hasFreed = true
            MAYBE_FREED: hasMaybeFreed = true
            ESCAPED, UNKNOWN: return UNKNOWN
    if hasMaybeFreed or (hasLive and hasFreed): return MAYBE_FREED
    if hasFreed:                                return FREED
    if hasLive:                                 return LIVE
    return UNKNOWN
```

**Порівняння з `MemoryState::getPointerState`:** на відміну від `MemoryState::getPointerState()`, `getAllocationState()` **явно** обробляє `AllocationState::UNKNOWN`, негайно повертаючи `UNKNOWN`!

#### 4.1.2 `checkDereference(VariableId id)` (`uaf.cpp:63–84`)

Повертає `true` **тоді і лише тоді**, коли виконуються всі п’ять умов:
1. `memory.getPointer(id) != nullptr`
2. `!pointer->targets.empty()`
3. `!pointer->mayBeNull`
4. `memory.getPointerState(id) == PointerState::VALID`
5. `getAllocationState(id) == AllocationState::LIVE`

Зокрема, `NULLPTR` повертає `false` (нульовий вказівник не можна розіменовувати).

#### 4.1.3 `checkPointerUse(VariableId id)` (`uaf.cpp:86–101`)

Повертає `true`, якщо:
- `pointer != nullptr` І `pointer->state == PointerState::NULLPTR` (використання без розіменування дозволене), **АБО**
- `pointer != nullptr`, `!pointer->targets.empty()`, `memory.getPointerState(id) == PointerState::VALID` і `getAllocationState(id) == AllocationState::LIVE`.

**Крайній випадок:** для множини цілей `{LIVE, UNKNOWN}` метод `memory.getPointerState(id)` повертає `VALID` (через відсутній `case UNKNOWN:` у `pointer.cpp`), **але** `getAllocationState(id)` повертає `UNKNOWN`, тому обидві перевірки безпечно дають `false`.

#### 4.1.4 `resolvePointer(VariableId id) const` (`uaf.cpp:103–112`)

- Повертає `std::nullopt`, якщо `pointer == nullptr` або `pointer->targets.size() != 1`.
- Інакше повертає `*pointer->targets.begin()` (без перевірки стану `LIVE`/`FREED`).

---

### 4.2 Приватний помічник `analyzePointer(VariableId id, const MemoryState& state)` (`uaf.cpp:116–194`)

```text
Вхід:  id (VariableId), state (const MemoryState&)
Вихід: UAFResult

1. pointer = state.getPointer(id)
2. if pointer == nullptr:                 return UNKNOWN
3. if pointer.state == NULLPTR:           return SAFE
4. if pointer.state == DANGLING:          return USE_AFTER_FREE
5. if pointer.state != VALID or pointer.targets is empty:
                                          return UNKNOWN
6. hasLive = hasFreed = hasMaybeFreed = hasUnknown = false
7. for allocId in pointer.targets:
8.     if allocId not in state.allocations:
9.         hasUnknown = true; continue
10.    switch state.allocations[allocId].state:
11.        LIVE:              hasLive = true
12.        FREED:             hasFreed = true
13.        MAYBE_FREED:       hasMaybeFreed = true
14.        ESCAPED, UNKNOWN:  hasUnknown = true
15. if hasFreed or hasMaybeFreed:
16.     if not hasLive and not hasUnknown and not hasMaybeFreed and not pointer.mayBeNull:
17.         return USE_AFTER_FREE
18.     return POSSIBLE_UAF
19. if hasUnknown: return UNKNOWN
20. if hasLive:    return SAFE
21. return UNKNOWN
```

#### Повна таблиця рішень за множиною цілей (коли `pointer.state == VALID` і `targets` непорожня)

| Стани в `targets` | `mayBeNull` | Результат `UAFResult` |
|---|---|---|
| Лише `{LIVE}` | `false` або `true` | **`SAFE`** *(примітка: `mayBeNull` ігнорується за наявності лише `LIVE`!)* |
| Лише `{FREED}` | `false` | **`USE_AFTER_FREE`** |
| Лише `{FREED}` | `true` | **`POSSIBLE_UAF`** |
| `{MAYBE_FREED}` (будь-яка комбінація) | будь-який | **`POSSIBLE_UAF`** |
| `{LIVE, FREED}` | будь-який | **`POSSIBLE_UAF`** |
| `{FREED, UNKNOWN}` / `{FREED, ESCAPED}` | будь-який | **`POSSIBLE_UAF`** |
| `{LIVE, UNKNOWN}` / лише `{UNKNOWN}` | будь-який | **`UNKNOWN`** |

**Тонка взаємодія з `DataFlowSolver`:** `analyzePointer` перевіряє збережене поле `pointer->state`, а **не** `state.getPointerState(id)`. Оскільки `MemoryState::freeAllocation()` **не** змінює `PointerInfo::state` із `VALID` на `DANGLING`, звільнені вказівники проходять крок 5 зі станом `VALID` і коректно виявляються на кроці 10 через `state.allocations`. Однак якщо вказівник був злитий із `VALID` і `DANGLING`, `MemoryStateMerger::mergePointer()` записує `state = UNKNOWN`, через що крок 5 повертає **`UNKNOWN` замість `POSSIBLE_UAF`!**

---

### 4.3 `analyzeInstruction(instruction, state)` (`uaf.cpp:196–250`)

#### Перевірений критичний дефект 1 — `IRcode::STORE` (рядки 215–228)

Точний проблемний фрагмент:
```cpp
        case IRcode::STORE:
        {
            if (
                instruction.operands.size() != 2 ||
                instruction.operands[0].type != IRType::PTR
            ) {
                return UAFResult::UNKNOWN;

            const VariableId pointerId =
                instruction.operands[0].id;

            return analyzePointer(pointerId, state);
            }
        }
```

Причина: закриваюча дужка `}` оператора `if` стоїть **після** `return analyzePointer(pointerId, state);` замість того, щоб закривати гілку після `return UAFResult::UNKNOWN;`.
Наслідки:
- Невалідний `STORE` повертає `UNKNOWN`.
- Оголошення `pointerId` і виклик `return analyzePointer(...)` — **недосяжний мертвий код**.
- Кожен **валідний** `STORE` минає `if`, виходить із `switch` і завершує не-`void` функцію без `return` — **невизначена поведінка (UB) у C++** (`-Wreturn-type`).

#### Перевірений критичний дефект 2 — `IRcode::CALL` (рядки 230–244)

Точний проблемний фрагмент:
```cpp
        case IRcode::CALL:
        {
            for (const IRValue& operand : instruction.operands)
            {
                if (operand.type != IRType::PTR) {
                    continue;

                return UAFResult::UNKNOWN;
                }
            }

            return UAFResult::SAFE;
        }
```

Причина: закриваюча дужка `}` стоїть **після** `return UAFResult::UNKNOWN;` замість того, щоб іти після `continue;`.
Наслідки: `return UAFResult::UNKNOWN;` недосяжний, а `CALL` **завжди** повертає `UAFResult::SAFE` без перевірки жодного аргумента-вказівника.

#### Інші опкоди в `analyzeInstruction`

- `IRcode::LOAD`: вимагає `operands.size() == 1 && operands[0].type == IRType::PTR`; викликає `analyzePointer(operands[0].id, state)`.
- `default:` (`ADD`, `SUB`, `MUL`, `DIV`, `ALLOC`, `FREE`, `RET`, `JMP`, `BR`, `CONST`): повертає `UAFResult::SAFE`. *(`FREE` і `RET` не перенаправляються до `analyzeFree` / `analyzeReturn`!)*

---

### 4.4 `analyzeReturn(instruction, state)` (`uaf.cpp:253–304`)

| Умова | Результат |
|---|---|
| `instruction.opcode != IRcode::RET` | `UNKNOWN` |
| `instruction.operands.empty()` (повернення з `void`!) | `UNKNOWN` |
| `instruction.operands.size() > 1` | `UNKNOWN` |
| `instruction.operands[0].type != IRType::PTR` | `SAFE` |
| `state.getPointerState(id) == DANGLING` | `USE_AFTER_FREE` |
| `state.getPointerState(id) == NULLPTR` | `SAFE` |
| `state.getPointerState(id) == VALID` | `SAFE` |
| `state.getPointerState(id) == UNKNOWN` | `UNKNOWN` |

**Крайні випадки:**
- Валідний `void`-повернення (0 операндів) дає `UNKNOWN` замість `SAFE`.
- Повернення вказівника на `MAYBE_FREED` дає `UNKNOWN` (через `getPointerState`) замість `POSSIBLE_UAF`.

---

### 4.5 `analyzeFree(VariableId id, const MemoryState& state)` (`uaf.cpp:307–396`)

```text
Вхід:  id (VariableId), state (const MemoryState&)
Вихід: UAFResult

1. pointerState = state.getPointerState(id)   // обчислюється, НІДЕ НЕ ВИКОРИСТОВУЄТЬСЯ!
2. pointer = state.getPointer(id)
3. if pointer == nullptr:                     return UNKNOWN
4. if pointer.state == NULLPTR:               return SAFE   (free(nullptr) безпечне)
5. if pointer.targets is empty:               return UNKNOWN
6. hasLive = hasFreed = hasMaybeFreed = hasUnknown = false
7. for allocId in pointer.targets:
8.     if allocId not in state.allocations:
9.         hasUnknown = true; continue
10.    alloc = state.allocations[allocId]
11.    if not alloc.isHeap:                   return UNKNOWN
12.    оновити прапорці для LIVE / FREED / MAYBE_FREED / ESCAPED / UNKNOWN
13. if hasLive and not hasFreed and not hasMaybeFreed and not hasUnknown:
        return SAFE
14. if not hasLive and hasFreed and not hasMaybeFreed and not hasUnknown:
        return DOUBLE_FREE
15. return UNKNOWN
```

**Прогалини:**
- `pointerState` у рядку 315 не використовується.
- Не-купові алокації (`!alloc.isHeap`) повертають `UNKNOWN`.
- Змішані `{LIVE, FREED}` або `{MAYBE_FREED}` повертають `UNKNOWN` — `analyzeFree` ніколи не повертає `POSSIBLE_UAF`.
- `pointer->mayBeNull` не перевіряється для `LIVE`-цілей.

---

### 4.6 `analyzeCall(instruction, state)` (`uaf.cpp:401–446`)

Коміт `4e1e42f` прямо зазначає, що `analyzeCall()` є незавершеною реалізацією в процесі розробки:

- Не-`CALL` опкод → `{ UAFResult::UNKNOWN }`.
- 0 операндів (наприклад, `call foo()`) → `{ UAFResult::UNKNOWN }` замість порожнього вектора.
- Для кожного `PTR`-операнда обчислює `pointerState = state.getPointerState(operand.id)`:

```cpp
switch (pointerState) {
    case PointerState::DANGLING: {
        results.push_back(UAFResult::USE_AFTER_FREE);
        continue;
    }
    case PointerState::NULLPTR: {
        results.push_back(UAFResult::SAFE);
        // ВІДСУТНІЙ break/continue -> FALLTHROUGH!
    }
    case PointerState::VALID: {
        results.push_back(UAFResult::SAFE);
        // ВІДСУТНІЙ break/continue -> FALLTHROUGH!
    }
    default: {
        results.push_back(UAFResult::UNKNOWN);
    }
}
```

#### Перевірений критичний дефект 3 — fallthrough у `switch`

| `pointerState` | Елементи, записані у `results` |
|---|---|
| `DANGLING` | `[USE_AFTER_FREE]` (1 елемент — коректно) |
| `NULLPTR` | `[SAFE, SAFE, UNKNOWN]` (**3 елементи!**) |
| `VALID` | `[SAFE, UNKNOWN]` (**2 елементи!**) |
| `UNKNOWN` | `[UNKNOWN]` (1 елемент) |

Через відсутність `break`/`continue` вектор `results` не має відповідності 1:1 із аргументами-вказівниками. У рядку 442 також обчислюється та відкидається `unknowns`.

---

### 4.7 Аналіз складності

| Метод | Часова складність (у середньому) | Просторова складність |
|---|---|---|
| `getAllocationState`, `checkDereference`, `checkPointerUse`, `analyzePointer`, `analyzeFree` | $O(\|targets\|)$ | $O(1)$ |
| `resolvePointer`, `analyzeReturn` | $O(1)$ (крім `getPointerState` всередині `analyzeReturn`: $O(\|targets\|)$) | $O(1)$ |
| `analyzeInstruction` | $O(\|targets\|)$ для `LOAD`; $O(\|operands\|)$ для `CALL` | $O(1)$ |
| `analyzeCall` | $O(\sum_{op \in \text{PTR}} \|targets(op)\|)$ | $O(\|\text{operands}\|)$ |

---

## 5. Публічний API та інтерфейси

### 5.1 `uaf_state.h`

| Символ | Вид | Поля / елементи |
|---|---|---|
| `UAFResult` | `enum class` | `SAFE`, `USE_AFTER_FREE`, `DOUBLE_FREE`, `POSSIBLE_UAF`, `UNKNOWN` |
| `FreeInfo` | `struct` | `cfg::blockId block;` *(не використовується)* |
| `UAFDiagnostic` | `struct` | `UAFResult result; VariableId pointer; AllocationId allocation; cfg::blockId block;` *(не використовується)* |

### 5.2 `class analyzeUAF` (`uaf_methods.h`)

| Метод | Сигнатура | Джерело стану |
|---|---|---|
| Конструктор | `explicit analyzeUAF(MemoryState& memory)` | Зберігає `MemoryState&` |
| `getAllocationState` | `AllocationState getAllocationState(AllocationId id) const` *(тіло бере `VariableId`)* | `this->memory` |
| `checkDereference` | `bool checkDereference(VariableId id)` | `this->memory` |
| `checkPointerUse` | `bool checkPointerUse(VariableId id)` | `this->memory` |
| `resolvePointer` | `std::optional<AllocationId> resolvePointer(VariableId id) const` | `this->memory` |
| `analyzeInstruction` | `UAFResult analyzeInstruction(const IRInstruction&, const MemoryState&) const` | параметр `state` |
| `analyzeFree` | `UAFResult analyzeFree(VariableId id, const MemoryState&) const` | параметр `state` |
| `analyzeCall` | `std::vector<UAFResult> analyzeCall(const IRInstruction&, const MemoryState&) const` | параметр `state` |
| `analyzeReturn` | `UAFResult analyzeReturn(const IRInstruction&, const MemoryState&) const` | параметр `state` |

---

## 6. Приклади та сценарії використання

### 6.1 Покрокова траса: Use-After-Free на `LOAD`

```cpp
MemoryState ms;
AllocationId a = ms.createAllocation(); // alloc[1] = {1, LIVE, 0, true}
ms.bindPointer(10, a);                  // ptr[10]  = {VALID, {1}, false}
ms.freeAllocation(a);                   // alloc[1] = {1, FREED, 0, true}
                                        // Примітка: ptr[10].state ДОСІ VALID!

analyzeUAF uaf(ms);
bool derefOk = uaf.checkDereference(10); // getPointerState(10) == DANGLING -> false

IRInstruction load{};
load.opcode = IRcode::LOAD;
load.operands.push_back(IRValue{10, IRType::PTR});
load.result = IRValue{11, IRType::I32};

UAFResult r = uaf.analyzeInstruction(load, ms);
// analyzePointer бачить ptr[10].state == VALID, перевіряє targets={1},
// знаходить alloc[1].state == FREED, !hasLive, !hasUnknown, !hasMaybeFreed, !mayBeNull
// -> повертає UAFResult::USE_AFTER_FREE
```

### 6.2 Покрокова траса: виявлення Double-Free

```cpp
UAFResult rf = uaf.analyzeFree(10, ms);
// targets={1}, alloc[1].isHeap==true, alloc[1].state==FREED
// !hasLive && hasFreed && !hasMaybeFreed && !hasUnknown
// -> повертає UAFResult::DOUBLE_FREE
```

---

## 7. Обмеження та перевірені дефекти

1. **Не збирається з кореневого CMake:** `safetifier/sair/CMakeLists.txt` не має `add_subdirectory(analyses)`.
2. **Відсутній `#include <vector>`** в `uaf_methods.h` (покладається на транзитивне підключення).
3. **Недосяжний код і UB для `STORE`** в `analyzeInstruction()` (помилкова `}`).
4. **`CALL` завжди повертає `SAFE`** в `analyzeInstruction()` (помилкова `}`).
5. **Fallthrough у `switch` в `analyzeCall()`** (підтверджений WIP у коміті `4e1e42f`).
6. **`analyzeInstruction()` ігнорує `FREE` та `RET`** (повертає `SAFE` через `default:`).
7. **`analyzePointer()` повертає `UNKNOWN` замість `POSSIBLE_UAF`** після злиття `VALID` + `DANGLING`, а також ігнорує `mayBeNull`, якщо всі цілі `LIVE`.
8. **`analyzeReturn()` повертає `UNKNOWN` для 0-операндного `void` `RET`.**
9. **`analyzeFree()` ніколи не повертає `POSSIBLE_UAF`.**
10. **Оманливе оголошення** `getAllocationState(AllocationId id)` (фактично шукає `VariableId`).
11. **Невикористовувані сутності:** `FreeInfo`, `UAFDiagnostic`, `analyzeUAF::messtype`, `pointerState` в `analyzeFree`, `unknowns` в `analyzeCall`, `#include <iostream>` у `uaf.cpp`.
12. **Немає аналізу витоків, емісії діагностик і модульних тестів.**

---

**Пов’язані матеріали:** [Індекс SAIR](index.md) · [Dataflow і розв’язувач](dataflow-and-solver.md) · [Модель стану пам’яті](../memory-state.md) · [Злиття станів пам’яті](../memory-state-merging.md) · [Перевірені проблеми](../../development/verified-issues.md)
