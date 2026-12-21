# Memory State (`safetifier/state/`)

**Language:** English | [Українська](../../uk/safetifier/memory-state.md)

---

## 1. Introduction

**Location:** `compiler/tkc_static_analysis/safetifier/state/`

| File | Lines | Responsibility |
|---|---|---|
| `memory_state.h` | 96 | Core aliases (`AllocationId`, `VariableId`), enums (`FreeResult`, `AllocationState`, `PointerState`), structs (`AllocationInfo`, `PointerInfo`, `MemoryState`), and inline `createAllocation()` |
| `src/allocation.cxx` | 36 | `MemoryState::freeAllocation(AllocationId)` |
| `src/pointer.cpp` | 111 | `bindPointer`, `copyPointer`, `setNullPointer`, `getPointer`, `getPointerState` |

**CMake target:** `tkc_sftr_state`

`MemoryState` is the foundational abstract memory model of **Safetifier**. It is designed as a reusable library component consumed by `MemoryStateMerger`, **SAIR** (`cfg::analysis_state`, `dataflowAnalysis`, `DataFlowSolver`, `analyzeUAF`), and the `borrow/MemoryModel/state.h` scaffolding.

---

## 2. Purpose and Responsibilities

`MemoryState` abstracts runtime heap and pointer behavior into finite per-allocation and per-pointer descriptors suitable for forward dataflow analysis:

1. **Allocation tracking:** Assigns unique monotonic `AllocationId` values (`1, 2, 3, ...`) and records lifecycle state (`LIVE`, `FREED`, `MAYBE_FREED`, `ESCAPED`, `UNKNOWN`), owning `VariableId`, and heap-origin flag (`isHeap`).
2. **Points-to tracking:** Maps each pointer `VariableId` to a `PointerInfo` containing a set of possible target `AllocationId`s (`std::unordered_set<AllocationId>`), a cached `PointerState`, and a `mayBeNull` flag.
3. **Transition primitives:** Provides explicit state-mutation operations for allocation creation, deallocation, pointer binding, pointer copying (aliasing), and nullification.
4. **Derived pointer-state evaluation:** Computes effective pointer validity (`getPointerState`) on demand by inspecting the current states of all target allocations rather than trusting stale cached `PointerInfo::state` values.

### Boundaries

- `MemoryState` does **not** track memory contents stored *inside* allocations (e.g., pointers written through `STORE` into heap structs or stack slots).
- `MemoryState` does **not** track byte sizes, offsets, pointer arithmetic, or array bounds.
- `MemoryState` does **not** automatically update `PointerInfo::state` across all aliases when `freeAllocation()` is called; instead, `getPointerState()` derives liveness dynamically from `allocations`.
- `MemoryState` does **not** manage borrowing exclusivity (`SHARED`/`MUTABLE`); that is separated into `safetifier/borrow/`.

---

## 3. Architecture

### 3.1 Data Model Diagram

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

### 3.2 Allocation State Machine

```mermaid
stateDiagram-v2
    [*] --> LIVE : createAllocation()
    LIVE --> FREED : freeAllocation() [isHeap == true]
    LIVE --> MAYBE_FREED : MemoryStateMerger::merge()\nor uncertain FREE in transferInstruction
    FREED --> MAYBE_FREED : MemoryStateMerger::merge(FREED, LIVE)
    LIVE --> ESCAPED : MemoryStateMerger::merge(LIVE, ESCAPED)
    FREED --> ESCAPED : MemoryStateMerger::merge(FREED, ESCAPED)
    MAYBE_FREED --> ESCAPED : MemoryStateMerger::merge(MAYBE_FREED, ESCAPED)
    UNKNOWN --> ESCAPED : MemoryStateMerger::merge(UNKNOWN, ESCAPED)
```

*(Note: `MemoryState` itself only transitions `LIVE → FREED` in `freeAllocation()`. `MAYBE_FREED`, `ESCAPED`, and `UNKNOWN` are produced by `MemoryStateMerger`, `dataflowAnalysis::transferInstruction`, or caller initialization.)*

### 3.3 Ownership and Aliasing Semantics

- `MemoryState` is a plain value struct with standard C++ copy/move semantics. Cloning a `MemoryState` deep-copies both `allocations` and `pointers` (including every `std::unordered_set<AllocationId>`).
- Multiple `VariableId` keys in `pointers` may simultaneously contain the same `AllocationId` in their `targets` set (e.g., after `copyPointer(dst, src)`).
- `AllocationInfo::owner` is a single `VariableId` (default `0` meaning "no owner"). `createAllocation()` leaves `owner = 0`; `dataflowAnalysis::transferInstruction(ALLOC)` explicitly sets `owner = result->id`, and `freeAllocation()` resets `owner = 0`.
- `getPointer(variable)` returns a raw `const PointerInfo*` pointing directly into the `std::unordered_map` bucket. It remains valid across insertions into `pointers` (per C++ `unordered_map` guarantees) **until** `variable` is erased or the `MemoryState` is destroyed/moved.

---

## 4. Internal Implementation

### 4.1 Type Aliases and Enumerations (`memory_state.h`)

```cpp
using AllocationId = uint64_t;
using VariableId   = uint64_t;
```

- **Sentinel conventions:** `AllocationId` begins at `1` (`nextAllocationId = 1`); `0` is never generated by `createAllocation()`. `VariableId = 0` is used as the "no owner" sentinel in `AllocationInfo::owner`.

#### `enum class FreeResult`

| Enumerator | Returned when |
|---|---|
| `FREED` | Allocation existed, `isHeap == true`, and `state == LIVE`; transitioned to `FREED` |
| `UNKNOWN_ALLOCATION` | `id` is not present in `allocations` |
| `DOUBLE_FREE` | `id` exists, `isHeap == true`, and `state == FREED` |
| `MAYBE_FREED` | `id` exists, `isHeap == true`, and `state == MAYBE_FREED` |
| `NOT_HEAP` | `id` exists and `isHeap == false` |
| `UNKNOWN_STATE` | `id` exists, `isHeap == true`, and `state == ESCAPED` or `UNKNOWN` |

#### `enum class AllocationState`

| Enumerator | Meaning |
|---|---|
| `LIVE` | Allocation is currently active and valid to access or free |
| `FREED` | Allocation has definitely been deallocated |
| `MAYBE_FREED` | Allocation was freed on at least one incoming path, or via an ambiguous/nullable pointer |
| `ESCAPED` | Allocation escaped local analysis control (e.g., merged from an escaped path) |
| `UNKNOWN` | Allocation state cannot be determined |

#### `enum class PointerState`

| Enumerator | Meaning |
|---|---|
| `NULLPTR` | Pointer is definitely null (`targets` empty, `mayBeNull = true`) |
| `VALID` | Pointer definitely refers to one or more `LIVE` allocations and `!mayBeNull` |
| `DANGLING` | Pointer refers to one or more `FREED` allocations (and no `LIVE`/`MAYBE_FREED`/`ESCAPED` allocations) |
| `UNKNOWN` | Pointer is untracked, uninitialized, mixed `LIVE`+`FREED`, nullable, or targets `MAYBE_FREED`/`ESCAPED`/`UNKNOWN` |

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

- **Preconditions:** None (assumes `nextAllocationId` has not wrapped around `UINT64_MAX`).
- **Postconditions:** `allocations[id]` exists with `{id, LIVE, owner=0, isHeap=true}`; `nextAllocationId` is incremented by `1`.
- **Complexity:** $O(1)$ average, $O(A)$ worst-case on hash rehash.

---

### 4.3 `freeAllocation(AllocationId id)` (`src/allocation.cxx`)

```text
Inputs:  id (AllocationId)
Outputs: FreeResult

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
10. return UNKNOWN_STATE   // handles AllocationState::UNKNOWN
```

- **Important invariant:** `freeAllocation()` **never** removes the `AllocationInfo` entry from `allocations`. Keeping the `FREED` record is essential so that subsequent `freeAllocation(id)` calls detect `DOUBLE_FREE` and `getPointerState()` detects `DANGLING` across all aliases.
- **Important invariant:** `freeAllocation()` does **not** iterate over `pointers` to mutate `PointerInfo::state`. Aliases retain `PointerInfo::state == VALID` in the map; callers must use `getPointerState()` (or inspect `allocations`) to observe `DANGLING`.
- **Complexity:** $O(1)$ average.

---

### 4.4 Pointer Binding, Copying, and Nullification (`src/pointer.cpp`)

#### `bindPointer(VariableId variable, AllocationId allocation)`

1. Checks `if (!allocations.contains(allocation)) return false;`.
2. Constructs `PointerInfo pointer`: `state = PointerState::VALID`, `targets = { allocation }`, `mayBeNull = false` (default).
3. Calls `pointers.insert_or_assign(variable, std::move(pointer))`.
4. Returns `true`.

**Edge case:** Re-binding a variable that previously pointed to `alloc 1` overwrites its `targets` set with `{ alloc 2 }` and resets `mayBeNull = false`.

#### `copyPointer(VariableId destination, VariableId source)`

1. Looks up `source` in `pointers`. If missing, returns `false` **without** modifying `pointers[destination]`.
2. Copies `it->second` (`PointerInfo`) via `pointers.insert_or_assign(destination, it->second)`.
3. Returns `true`.

**Edge case:** Self-copy (`copyPointer(x, x)`) looks up `x`, copies `x`'s `PointerInfo`, and reassigns it (safe, though `std::unordered_map::insert_or_assign` copies the struct).

#### `setNullPointer(VariableId variable)`

1. Constructs `PointerInfo`: `state = PointerState::NULLPTR`, `targets = {}`, `mayBeNull = true`.
2. Calls `pointers.insert_or_assign(variable, std::move(pointer))`.

#### `getPointer(VariableId variable) const`

Returns `&it->second` if found in `pointers`, else `nullptr`.

---

### 4.5 Derived Pointer-State Query: `getPointerState(VariableId variable) const` (`src/pointer.cpp:52–109`)

```text
Inputs:  variable (VariableId)
Outputs: PointerState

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
14.         // DEFECT: AllocationState::UNKNOWN is missing from this switch!
15. if hasLive and hasFreed: return UNKNOWN
16. if hasFreed:             return DANGLING
17. if pointer.mayBeNull:    return UNKNOWN
18. if hasLive:              return VALID
19. return UNKNOWN
```

#### Complete Truth Table for `getPointerState` (Non-Empty `targets`)

| Allocation states present in `targets` | `mayBeNull` | Returned `PointerState` | Expected? |
|---|---|---|---|
| `{LIVE}` | `false` | `VALID` | Yes |
| `{LIVE}` | `true` | `UNKNOWN` | Yes (nullable) |
| `{FREED}` | `false` | `DANGLING` | Yes |
| `{FREED}` | `true` | **`DANGLING`** | Subtle: `hasFreed` runs before `mayBeNull` |
| `{LIVE, FREED}` | `false` or `true` | `UNKNOWN` | Yes |
| Any containing `MAYBE_FREED` or `ESCAPED` | `false` or `true` | `UNKNOWN` | Yes |
| Any containing a missing `AllocationId` | `false` or `true` | `UNKNOWN` | Yes |
| `{UNKNOWN}` only | `false` or `true` | `UNKNOWN` (via final fallback) | Yes |
| `{LIVE, UNKNOWN}` | `false` | **`VALID`** | **Bug:** `AllocationState::UNKNOWN` is skipped! |
| `{FREED, UNKNOWN}` | `false` | **`DANGLING`** | **Bug:** `AllocationState::UNKNOWN` is skipped! |

**Verified defect in `getPointerState`:** The `switch (allocation->second.state)` has cases for `LIVE`, `FREED`, `MAYBE_FREED`, and `ESCAPED`, but **omits `AllocationState::UNKNOWN`**. When a pointer's `targets` set contains `{1, 2}` where allocation `1` is `LIVE` and allocation `2` is `UNKNOWN`, allocation `2` is silently ignored and `getPointerState()` falsely reports `PointerState::VALID`!

**Complexity:** $O(|targets|)$ average time, $O(1)$ space.

---

## 5. Public API and Interfaces

All declarations reside in `compiler/tkc_static_analysis/safetifier/state/memory_state.h`:

| Symbol | Kind | Signature / Fields |
|---|---|---|
| `AllocationId` | Type alias | `using AllocationId = uint64_t;` |
| `VariableId` | Type alias | `using VariableId = uint64_t;` |
| `FreeResult` | `enum class` | `FREED`, `UNKNOWN_ALLOCATION`, `DOUBLE_FREE`, `MAYBE_FREED`, `NOT_HEAP`, `UNKNOWN_STATE` |
| `AllocationState` | `enum class` | `LIVE`, `FREED`, `MAYBE_FREED`, `ESCAPED`, `UNKNOWN` |
| `PointerState` | `enum class` | `NULLPTR`, `VALID`, `DANGLING`, `UNKNOWN` |
| `AllocationInfo` | `struct` | `AllocationId id; AllocationState state = LIVE; VariableId owner = 0; bool isHeap = true;` |
| `PointerInfo` | `struct` | `PointerState state = UNKNOWN; std::unordered_set<AllocationId> targets; bool mayBeNull = false;` |
| `MemoryState::createAllocation` | Method | `AllocationId createAllocation()` |
| `MemoryState::freeAllocation` | Method | `FreeResult freeAllocation(AllocationId id)` |
| `MemoryState::setNullPointer` | Method | `void setNullPointer(VariableId variable)` |
| `MemoryState::copyPointer` | Method | `bool copyPointer(VariableId destination, VariableId source)` |
| `MemoryState::bindPointer` | Method | `bool bindPointer(VariableId variable, AllocationId allocation)` |
| `MemoryState::getPointerState` | Method | `PointerState getPointerState(VariableId variable) const` |
| `MemoryState::getPointer` | Method | `const PointerInfo* getPointer(VariableId variable) const` |

---

## 6. Examples and Usage Scenarios

### 6.1 Alias Tracking and Dangling Detection

```cpp
MemoryState ms;

// 1. Allocate and bind pointer p (VariableId = 10)
AllocationId a1 = ms.createAllocation(); // a1 == 1, LIVE, isHeap == true
ms.bindPointer(10, a1);                  // pointers[10] = {VALID, {1}, false}

// 2. Alias q (VariableId = 11) = p
bool copied = ms.copyPointer(11, 10);    // true; pointers[11] = {VALID, {1}, false}

// 3. Free through a1
FreeResult r1 = ms.freeAllocation(a1);   // FreeResult::FREED; allocations[1].state = FREED
FreeResult r2 = ms.freeAllocation(a1);   // FreeResult::DOUBLE_FREE

// 4. Query both p and q
PointerState psP = ms.getPointerState(10); // PointerState::DANGLING
PointerState psQ = ms.getPointerState(11); // PointerState::DANGLING

// Note: raw PointerInfo::state is still VALID!
const PointerInfo* rawQ = ms.getPointer(11); // rawQ->state == PointerState::VALID
```

### 6.2 Stack / Non-Heap Protection

```cpp
MemoryState ms;
AllocationId stackObj = ms.createAllocation();
ms.allocations[stackObj].isHeap = false;
ms.bindPointer(20, stackObj);

FreeResult res = ms.freeAllocation(stackObj); // FreeResult::NOT_HEAP
// allocations[stackObj].state remains AllocationState::LIVE
```

---

## 7. Limitations and Verified Defects

1. **Missing `case AllocationState::UNKNOWN:`** in `getPointerState()` causes `{LIVE, UNKNOWN}` to report `VALID` and `{FREED, UNKNOWN}` to report `DANGLING`.
2. **`DANGLING` precedes `mayBeNull`** in `getPointerState()`, reporting `DANGLING` even when `mayBeNull == true`.
3. **Stale cached `PointerInfo::state`:** `freeAllocation()` does not update `pointers[...].state`, so code inspecting `PointerInfo::state` directly (like `analyzeUAF::analyzePointer` step 4) sees `VALID` instead of `DANGLING`.
4. **No `AllocationId` overflow guard** in `createAllocation()`.
5. **No memory-content or field model** (cannot represent pointers stored inside allocated memory).
6. **No leak-detection helper** (no method enumerates `LIVE` heap allocations with/without live pointers).
7. **Mixed file extensions:** `allocation.cxx` vs `pointer.cpp` and `memory_state_merging.cpp`.
8. **Zero unit tests** under `tests/`.

---

**Related:** [Safetifier Index](index.md) · [Memory State Merging](memory-state-merging.md) · [Borrow Model](borrow-model.md) · [SAIR Dataflow and Solver](sair/dataflow-and-solver.md) · [SAIR UAF Analysis](sair/uaf-analysis.md) · [Verified Issues](../development/verified-issues.md)
