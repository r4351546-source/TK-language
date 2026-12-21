# SAIR — Use-After-Free (UAF) Analysis

**Language:** English | [Українська](../../../uk/safetifier/sair/uaf-analysis.md)

---

## 1. Introduction

**Location:** `compiler/tkc_static_analysis/safetifier/sair/analyses/uaf/`

| File | Lines | Responsibility |
|---|---|---|
| `uaf_state.h` | 27 | `UAFResult`, `FreeInfo`, `UAFDiagnostic` |
| `uaf_methods.h` | 49 | `class analyzeUAF` declaration and private `messtype` enum |
| `uaf.cpp` | 447 | Implementations of `getAllocationState`, `checkDereference`, `checkPointerUse`, `resolvePointer`, `analyzePointer`, `analyzeInstruction`, `analyzeReturn`, `analyzeFree`, `analyzeCall` |
| `../CMakeLists.txt` | 9 | Defines `tkc_sftr_uaf_analysis` (currently **unreachable** from root CMake because `sair/CMakeLists.txt` omits `add_subdirectory(analyses)`) |

**Umbrella header:** `include/sair.hxx` (includes `uaf_methods.h` and `uaf_state.h`)

`analyzeUAF` is the sole safety-check consumer implemented under `sair/analyses/`. It classifies individual IR operations (`LOAD`, `STORE`, `CALL`, `RET`, `FREE`) and pointer queries using Safetifier's `MemoryState`.

---

## 2. Purpose and Responsibilities

- Classify pointer-based operations into five result states: `SAFE`, `USE_AFTER_FREE`, `DOUBLE_FREE`, `POSSIBLE_UAF`, and `UNKNOWN`.
- Reuse `MemoryState`, `PointerInfo`, and `AllocationInfo` from `safetifier/state/` without maintaining a parallel memory model.
- Provide two API styles (currently mixed on the same class):
  1. **Stateful queries** reading the bound `MemoryState& memory` member (`getAllocationState`, `checkDereference`, `checkPointerUse`, `resolvePointer`).
  2. **Stateless IR checks** accepting an explicit `const MemoryState& state` parameter (`analyzeInstruction`, `analyzeFree`, `analyzeCall`, `analyzeReturn`, and private `analyzePointer`).

### What `analyzeUAF` Does **Not** Do

- It does **not** detect memory leaks (no analysis checks for `LIVE` allocations at exit blocks).
- It does **not** traverse a CFG or run `DataFlowSolver`.
- It does **not** construct or emit `UAFDiagnostic` or `FreeInfo` instances.
- It does **not** integrate with `tkc_diagnostics` or print error messages (even though `<iostream>` is included in `uaf.cpp`).
- It does **not** handle `ALLOC` specially or check null-pointer dereferences as a separate error category (`NULLPTR` is actually classified as `SAFE` in several methods!).

---

## 3. Architecture

### 3.1 Class & Data Structure Relationships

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
    analyzeUAF --> MemoryState : non-owning ref
    analyzeUAF ..> IRInstruction : inspects
    analyzeUAF ..> UAFResult : returns
    UAFDiagnostic *-- UAFResult
```

### 3.2 Ownership and Lifetime Invariants

- `analyzeUAF::memory` is a **non-owning mutable reference** initialized via `explicit analyzeUAF(MemoryState& memory)`. The referenced `MemoryState` must outlive the `analyzeUAF` instance.
- Because all methods are `const` except `checkDereference` and `checkPointerUse`, `analyzeUAF` never mutates `memory`. (Both `checkDereference` and `checkPointerUse` are non-`const` only by omission — they perform read-only lookups.)
- Note the inconsistency between `this->memory` and the explicit `state` parameter: passing a different `MemoryState` to `analyzeInstruction(inst, otherState)` inspects `otherState`, while calling `checkDereference(id)` on the same object inspects `this->memory`.

### 3.3 Dispatch Flow Inside `analyzeInstruction`

```mermaid
flowchart TD
    IN(["analyzeInstruction(instruction, state)"]) --> SW{"instruction.opcode"}
    SW -- LOAD --> LD{"operands.size() == 1\nand operands[0].type == PTR?"}
    LD -- No --> RET_U1["return UNKNOWN"]
    LD -- Yes --> RET_P1["return analyzePointer(operands[0].id, state)"]

    SW -- STORE --> ST{"operands.size() != 2\nor operands[0].type != PTR?"}
    ST -- Yes --> RET_U2["return UNKNOWN\n(analyzePointer is UNREACHABLE here!)"]
    ST -- No --> UB["FALLS OFF END OF FUNCTION\n(Undefined Behavior!)"]

    SW -- CALL --> CL["for operand in operands:\n  if operand.type != PTR:\n    continue\n    (return UNKNOWN UNREACHABLE!)"]
    CL --> RET_S1["always returns SAFE!"]

    SW -- default --> RET_S2["return SAFE"]
```

---

## 4. Internal Implementation

### 4.1 Stateful Query Methods (Reading `this->memory`)

#### 4.1.1 `getAllocationState(id)` (`uaf.cpp:7–60`)

**Signature mismatch:** Declared in `uaf_methods.h` as `AllocationState getAllocationState(AllocationId id) const;` but defined in `uaf.cpp` as `AllocationState analyzeUAF::getAllocationState(VariableId id) const`. Because both `AllocationId` and `VariableId` are `uint64_t` aliases, the compiler accepts it silently — yet the implementation calls `memory.getPointer(id)` and therefore expects a **pointer `VariableId`**, **not** an `AllocationId`!

Algorithm:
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

**Comparison with `MemoryState::getPointerState`:** Unlike `MemoryState::getPointerState()`, `getAllocationState()` **does** handle `AllocationState::UNKNOWN` explicitly, returning `UNKNOWN` immediately instead of skipping it!

#### 4.1.2 `checkDereference(VariableId id)` (`uaf.cpp:63–84`)

Returns `true` **if and only if** all five conditions hold:
1. `memory.getPointer(id) != nullptr`
2. `!pointer->targets.empty()`
3. `!pointer->mayBeNull`
4. `memory.getPointerState(id) == PointerState::VALID`
5. `getAllocationState(id) == AllocationState::LIVE`

Notice that `NULLPTR` returns `false` (cannot dereference null).

#### 4.1.3 `checkPointerUse(VariableId id)` (`uaf.cpp:86–101`)

Returns `true` if:
- `pointer != nullptr` AND `pointer->state == PointerState::NULLPTR` (using/copying/passing a null pointer is allowed without dereferencing), **OR**
- `pointer != nullptr`, `!pointer->targets.empty()`, `memory.getPointerState(id) == PointerState::VALID`, and `getAllocationState(id) == AllocationState::LIVE`.

**Edge case:** If a pointer targets `{LIVE, UNKNOWN}`, `memory.getPointerState(id)` returns `VALID` (due to the missing `case UNKNOWN:` in `pointer.cpp`), **but** `getAllocationState(id)` returns `UNKNOWN`, so both `checkDereference` and `checkPointerUse` safely return `false`.

#### 4.1.4 `resolvePointer(VariableId id) const` (`uaf.cpp:103–112`)

- Returns `std::nullopt` if `pointer == nullptr` or `pointer->targets.size() != 1`.
- Otherwise returns `*pointer->targets.begin()` (without checking whether the allocation is `LIVE` or `FREED`).

---

### 4.2 Private Helper: `analyzePointer(VariableId id, const MemoryState& state)` (`uaf.cpp:116–194`)

```text
Inputs:  id (VariableId), state (const MemoryState&)
Outputs: UAFResult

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

#### Complete Target-Set Decision Table (when `pointer.state == VALID` and `targets` non-empty)

| Flags present in `targets` | `mayBeNull` | Returned `UAFResult` |
|---|---|---|
| `{LIVE}` only | `false` or `true` | **`SAFE`** *(note: `mayBeNull` is ignored when only `LIVE` targets exist!)* |
| `{FREED}` only | `false` | **`USE_AFTER_FREE`** |
| `{FREED}` only | `true` | **`POSSIBLE_UAF`** |
| `{MAYBE_FREED}` (any combo) | any | **`POSSIBLE_UAF`** |
| `{LIVE, FREED}` | any | **`POSSIBLE_UAF`** |
| `{FREED, UNKNOWN}` / `{FREED, ESCAPED}` | any | **`POSSIBLE_UAF`** |
| `{LIVE, UNKNOWN}` / `{UNKNOWN}` only | any | **`UNKNOWN`** |

**Subtle interaction with `DataFlowSolver`:** `analyzePointer` checks the stored `pointer->state`, **not** `state.getPointerState(id)`. Because `MemoryState::freeAllocation()` does **not** update `PointerInfo::state` from `VALID` to `DANGLING`, pointers freed via `freeAllocation()` enter step 5 with `pointer->state == VALID` and are still classified accurately via step 10 (`state.allocations`). However, if a pointer was merged from `VALID` and `DANGLING`, `MemoryStateMerger::mergePointer()` sets `pointer->state = UNKNOWN`, causing step 5 to return **`UNKNOWN` instead of `POSSIBLE_UAF`!**

---

### 4.3 `analyzeInstruction(instruction, state)` (`uaf.cpp:196–250`)

#### Verified Critical Bug 1 — `IRcode::STORE` (lines 215–228)

Exact offending code:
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

Root cause: The closing brace `}` of the `if` statement was placed **after** `return analyzePointer(pointerId, state);` instead of after `return UAFResult::UNKNOWN;`.
Observable effect:
- Invalid `STORE` returns `UNKNOWN`.
- `pointerId` and `return analyzePointer(pointerId, state);` are **unreachable dead code**.
- Every **valid** `STORE` skips the `if`, exits the `switch`, and falls off the end of a non-`void` function — **C++ Undefined Behavior** (`-Wreturn-type`).

#### Verified Critical Bug 2 — `IRcode::CALL` (lines 230–244)

Exact offending code:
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

Root cause: The closing brace `}` of the `if` statement was placed **after** `return UAFResult::UNKNOWN;` instead of after `continue;`.
Observable effect: `return UAFResult::UNKNOWN;` is unreachable dead code, and `CALL` **always** returns `UAFResult::SAFE` without inspecting a single pointer operand.

#### Other Opcodes in `analyzeInstruction`

- `IRcode::LOAD`: requires `operands.size() == 1 && operands[0].type == IRType::PTR`; calls `analyzePointer(operands[0].id, state)`.
- `default:` (`ADD`, `SUB`, `MUL`, `DIV`, `ALLOC`, `FREE`, `RET`, `JMP`, `BR`, `CONST`): returns `UAFResult::SAFE`. *(Note: `FREE` and `RET` are not routed to `analyzeFree` / `analyzeReturn`!)*

---

### 4.4 `analyzeReturn(instruction, state)` (`uaf.cpp:253–304`)

| Condition | Result |
|---|---|
| `instruction.opcode != IRcode::RET` | `UNKNOWN` |
| `instruction.operands.empty()` (void return!) | `UNKNOWN` |
| `instruction.operands.size() > 1` | `UNKNOWN` |
| `instruction.operands[0].type != IRType::PTR` | `SAFE` |
| `state.getPointerState(id) == DANGLING` | `USE_AFTER_FREE` |
| `state.getPointerState(id) == NULLPTR` | `SAFE` |
| `state.getPointerState(id) == VALID` | `SAFE` |
| `state.getPointerState(id) == UNKNOWN` | `UNKNOWN` |

**Edge cases:**
- A valid `void` return (`ret` with 0 operands) returns `UNKNOWN` instead of `SAFE`.
- Returning a pointer to a `MAYBE_FREED` allocation returns `UNKNOWN` (via `getPointerState`) rather than `POSSIBLE_UAF`.

---

### 4.5 `analyzeFree(VariableId id, const MemoryState& state)` (`uaf.cpp:307–396`)

```text
Inputs:  id (VariableId), state (const MemoryState&)
Outputs: UAFResult

1. pointerState = state.getPointerState(id)   // computed, NEVER USED!
2. pointer = state.getPointer(id)
3. if pointer == nullptr:                     return UNKNOWN
4. if pointer.state == NULLPTR:               return SAFE   (free(nullptr) is safe)
5. if pointer.targets is empty:               return UNKNOWN
6. hasLive = hasFreed = hasMaybeFreed = hasUnknown = false
7. for allocId in pointer.targets:
8.     if allocId not in state.allocations:
9.         hasUnknown = true; continue
10.    alloc = state.allocations[allocId]
11.    if not alloc.isHeap:                   return UNKNOWN
12.    update flags for LIVE / FREED / MAYBE_FREED / ESCAPED / UNKNOWN
13. if hasLive and not hasFreed and not hasMaybeFreed and not hasUnknown:
        return SAFE
14. if not hasLive and hasFreed and not hasMaybeFreed and not hasUnknown:
        return DOUBLE_FREE
15. return UNKNOWN
```

**Notable gaps:**
- `pointerState` on line 315 is unused dead computation.
- Non-heap allocations (`!alloc.isHeap`) return `UNKNOWN` instead of a distinct error.
- Mixed `{LIVE, FREED}` or `{MAYBE_FREED}` targets return `UNKNOWN` — `analyzeFree` never returns `POSSIBLE_UAF`.
- `pointer->mayBeNull` is not checked on `LIVE` targets.

---

### 4.6 `analyzeCall(instruction, state)` (`uaf.cpp:401–446`)

Commit `4e1e42f` explicitly states that `analyzeCall()` is an incomplete work-in-progress implementation:

- Non-`CALL` opcode → returns `{ UAFResult::UNKNOWN }`.
- Zero operands (e.g., `call foo()`) → returns `{ UAFResult::UNKNOWN }` instead of empty vector.
- For each `PTR` operand, computes `pointerState = state.getPointerState(operand.id)`:

```cpp
switch (pointerState) {
    case PointerState::DANGLING: {
        results.push_back(UAFResult::USE_AFTER_FREE);
        continue;
    }
    case PointerState::NULLPTR: {
        results.push_back(UAFResult::SAFE);
        // MISSING break/continue -> FALLTHROUGH!
    }
    case PointerState::VALID: {
        results.push_back(UAFResult::SAFE);
        // MISSING break/continue -> FALLTHROUGH!
    }
    default: {
        results.push_back(UAFResult::UNKNOWN);
    }
}
```

#### Verified Critical Bug 3 — Switch Fallthrough Vector Corruption

| `pointerState` | Elements pushed into `results` |
|---|---|
| `DANGLING` | `[USE_AFTER_FREE]` (1 element — correct) |
| `NULLPTR` | `[SAFE, SAFE, UNKNOWN]` (**3 elements!**) |
| `VALID` | `[SAFE, UNKNOWN]` (**2 elements!**) |
| `UNKNOWN` | `[UNKNOWN]` (1 element) |

Because of the missing `break`/`continue`, `results` does not even maintain a 1:1 correspondence with pointer operands! Line 442 also computes `auto unknowns = std::count(...)` and discards it.

---

### 4.7 Complexity Analysis

| Method | Time complexity (avg.) | Space complexity |
|---|---|---|
| `getAllocationState`, `checkDereference`, `checkPointerUse`, `analyzePointer`, `analyzeFree` | $O(\|targets\|)$ | $O(1)$ |
| `resolvePointer`, `analyzeReturn` | $O(1)$ (except `getPointerState` inside `analyzeReturn`: $O(\|targets\|)$) | $O(1)$ |
| `analyzeInstruction` | $O(\|targets\|)$ for `LOAD`; $O(\|operands\|)$ for `CALL` | $O(1)$ |
| `analyzeCall` | $O(\sum_{op \in \text{PTR}} \|targets(op)\|)$ | $O(\|\text{operands}\|)$ |

---

## 5. Public API and Interfaces

### 5.1 `uaf_state.h`

| Symbol | Kind | Fields / Enumerators |
|---|---|---|
| `UAFResult` | `enum class` | `SAFE`, `USE_AFTER_FREE`, `DOUBLE_FREE`, `POSSIBLE_UAF`, `UNKNOWN` |
| `FreeInfo` | `struct` | `cfg::blockId block;` *(unused)* |
| `UAFDiagnostic` | `struct` | `UAFResult result; VariableId pointer; AllocationId allocation; cfg::blockId block;` *(unused)* |

### 5.2 `class analyzeUAF` (`uaf_methods.h`)

| Method | Signature | State source |
|---|---|---|
| Constructor | `explicit analyzeUAF(MemoryState& memory)` | Stores `MemoryState&` |
| `getAllocationState` | `AllocationState getAllocationState(AllocationId id) const` *(body uses `VariableId`)* | `this->memory` |
| `checkDereference` | `bool checkDereference(VariableId id)` | `this->memory` |
| `checkPointerUse` | `bool checkPointerUse(VariableId id)` | `this->memory` |
| `resolvePointer` | `std::optional<AllocationId> resolvePointer(VariableId id) const` | `this->memory` |
| `analyzeInstruction` | `UAFResult analyzeInstruction(const IRInstruction&, const MemoryState&) const` | `state` arg |
| `analyzeFree` | `UAFResult analyzeFree(VariableId id, const MemoryState&) const` | `state` arg |
| `analyzeCall` | `std::vector<UAFResult> analyzeCall(const IRInstruction&, const MemoryState&) const` | `state` arg |
| `analyzeReturn` | `UAFResult analyzeReturn(const IRInstruction&, const MemoryState&) const` | `state` arg |

---

## 6. Examples and Usage Scenarios

### 6.1 Step-by-Step Trace: Use-After-Free on `LOAD`

```cpp
MemoryState ms;
AllocationId a = ms.createAllocation(); // alloc[1] = {1, LIVE, 0, true}
ms.bindPointer(10, a);                  // ptr[10]  = {VALID, {1}, false}
ms.freeAllocation(a);                   // alloc[1] = {1, FREED, 0, true}
                                        // Note: ptr[10].state is STILL VALID!

analyzeUAF uaf(ms);
bool derefOk = uaf.checkDereference(10); // getPointerState(10) == DANGLING -> false

IRInstruction load{};
load.opcode = IRcode::LOAD;
load.operands.push_back(IRValue{10, IRType::PTR});
load.result = IRValue{11, IRType::I32};

UAFResult r = uaf.analyzeInstruction(load, ms);
// analyzePointer sees ptr[10].state == VALID, scans targets={1},
// finds alloc[1].state == FREED, !hasLive, !hasUnknown, !hasMaybeFreed, !mayBeNull
// -> returns UAFResult::USE_AFTER_FREE
```

### 6.2 Step-by-Step Trace: Double-Free Detection

```cpp
UAFResult rf = uaf.analyzeFree(10, ms);
// targets={1}, alloc[1].isHeap==true, alloc[1].state==FREED
// !hasLive && hasFreed && !hasMaybeFreed && !hasUnknown
// -> returns UAFResult::DOUBLE_FREE
```

---

## 7. Limitations and Verified Defects

1. **Not built in root CMake:** `safetifier/sair/CMakeLists.txt` lacks `add_subdirectory(analyses)`.
2. **Missing `#include <vector>`** in `uaf_methods.h` (depends on transitive includes).
3. **`STORE` unreachable code + UB** in `analyzeInstruction()` (misplaced `}`).
4. **`CALL` always returns `SAFE`** in `analyzeInstruction()` (misplaced `}`).
5. **`analyzeCall()` switch fallthrough** (confirmed WIP in commit `4e1e42f`).
6. **`analyzeInstruction()` ignores `FREE` and `RET`** (returns `SAFE` via `default:`).
7. **`analyzePointer()` ignores `pointer->state == UNKNOWN`** after merging `VALID` + `DANGLING`, returning `UNKNOWN` rather than `POSSIBLE_UAF`, and ignores `mayBeNull` when only `LIVE` targets exist.
8. **`analyzeReturn()` treats 0-operand `void` `RET` as `UNKNOWN`.**
9. **`analyzeFree()` never returns `POSSIBLE_UAF`.**
10. **Misleading declaration** `getAllocationState(AllocationId id)` (actually looks up `VariableId`).
11. **Unused declarations/locals:** `FreeInfo`, `UAFDiagnostic`, `analyzeUAF::messtype`, `pointerState` in `analyzeFree`, `unknowns` in `analyzeCall`, `#include <iostream>` in `uaf.cpp`.
12. **No leak analysis, no diagnostic emission, and zero unit tests.**

---

**Related:** [SAIR Index](index.md) · [Dataflow and Solver](dataflow-and-solver.md) · [Memory State](../memory-state.md) · [Memory State Merging](../memory-state-merging.md) · [Verified Issues](../../development/verified-issues.md)
