# Memory State Merging (`MemoryStateMerger`)

**Language:** English | [Українська](../../uk/safetifier/memory-state-merging.md)

---

## 1. Introduction

**Location:** `compiler/tkc_static_analysis/safetifier/state/{memory_state_merging.h, src/memory_state_merging.cpp}`  
**CMake target:** `tkc_sftr_state`

`MemoryStateMerger` implements the abstract join operator ($\sqcup$) that combines `MemoryState` values across converging control-flow paths. It is invoked by `DataFlowSolver::mergePredecessors()` whenever a CFG basic block has incoming predecessor states.

---

## 2. Purpose and Responsibilities

- Combine `AllocationInfo` records conservatively when paths disagree on an allocation's lifecycle state, owner, or heap origin.
- Combine `PointerInfo` records by computing the set union of `targets` and conservative `mayBeNull` propagation.
- Handle asymmetric keys (present on one path only) via `std::optional` overloads.
- Provide a variadic-style fold over `std::vector<MemoryState>` for multi-predecessor CFG join points.

---

## 3. Architecture

All methods are stateless `public static` functions on `class MemoryStateMerger`:

```mermaid
flowchart TD
    VEC["merge(vector&lt;MemoryState&gt;)"] --> BIN["merge(state1, state2)"]
    BIN --> ALLOC["mergeAllocation(optional&lt;AllocationInfo&gt;, optional&lt;AllocationInfo&gt;)"]
    BIN --> PTR["mergePointer(optional&lt;PointerInfo&gt;, optional&lt;PointerInfo&gt;)"]
    ALLOC --> ALLOC2["mergeAllocation(AllocationInfo, AllocationInfo)"]
    PTR --> PTR2["mergePointer(PointerInfo, PointerInfo)"]
```

---

## 4. Internal Implementation

### 4.1 Allocation Join Rules (`mergeAllocation`)

#### Binary Value Overload (`mergeAllocation(const AllocationInfo& a, const AllocationInfo& b)`)

```text
Inputs:  a, b (AllocationInfo)
Outputs: merged (AllocationInfo)

1. merged = a                          // inherits a.id!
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

Complete state-join matrix (`a.state` × `b.state`):

| `a.state` \ `b.state` | `LIVE` | `FREED` | `MAYBE_FREED` | `ESCAPED` | `UNKNOWN` |
|---|---|---|---|---|---|
| `LIVE` | `LIVE` | `MAYBE_FREED` | `MAYBE_FREED` | `ESCAPED` | `MAYBE_FREED` |
| `FREED` | `MAYBE_FREED` | `FREED` | `MAYBE_FREED` | `ESCAPED` | `MAYBE_FREED` |
| `MAYBE_FREED` | `MAYBE_FREED` | `MAYBE_FREED` | `MAYBE_FREED` | `ESCAPED` | `MAYBE_FREED` |
| `ESCAPED` | `ESCAPED` | `ESCAPED` | `ESCAPED` | `ESCAPED` | `ESCAPED` |
| `UNKNOWN` | `MAYBE_FREED` | `MAYBE_FREED` | `MAYBE_FREED` | `ESCAPED` | `UNKNOWN` |

#### `std::optional` Overload (`mergeAllocation(opt a, opt b)`)

- If `a && b` → `mergeAllocation(*a, *b)`.
- If `a` only → returns `*a` **verbatim**.
- If `b` only → returns `*b` **verbatim**.
- If neither → returns `AllocationInfo{}` (note: `AllocationInfo::id` has **no** default member initializer in `memory_state.h`, so `id` is **uninitialized** in this fallback!).

#### Field-Level Subtle Details

- **`id`:** `merged = a` copies `a.id`. When called from `merge(state1, state2)` on matching map keys, `a.id == b.id == id`. When called directly by a user with mismatched `id`s, `a.id` wins silently.
- **`owner`:** Preserved only when both paths agree (`a.owner == b.owner`); otherwise reset to `0` ("no single owner").
- **`isHeap`:** Conjunction (`a.isHeap && b.isHeap`). If one path has `isHeap == false` and the other `isHeap == true`, `merged.isHeap` becomes `false`, causing `freeAllocation()` to return `NOT_HEAP` after merge.

---

### 4.2 Pointer Join Rules (`mergePointer`)

#### Binary Value Overload (`mergePointer(const PointerInfo& a, const PointerInfo& b)`)

```text
Inputs:  a, b (PointerInfo)
Outputs: merged (PointerInfo)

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

Complete pointer-state join matrix (`a.state` × `b.state`):

| `a.state` \ `b.state` | `NULLPTR` | `VALID` | `DANGLING` | `UNKNOWN` |
|---|---|---|---|---|
| `NULLPTR` | `NULLPTR` (`mayBeNull=true`) | `UNKNOWN` (`mayBeNull=true`) | `UNKNOWN` (`mayBeNull=true`) | `UNKNOWN` (`mayBeNull=true`) |
| `VALID` | `UNKNOWN` (`mayBeNull=true`) | `VALID` | `UNKNOWN` | `UNKNOWN` |
| `DANGLING` | `UNKNOWN` (`mayBeNull=true`) | `UNKNOWN` | `DANGLING` | `UNKNOWN` |
| `UNKNOWN` | `UNKNOWN` (`mayBeNull=true`) | `UNKNOWN` | `UNKNOWN` | `UNKNOWN` |

#### `std::optional` Overload (`mergePointer(opt a, opt b)`)

- If `a && b` → `mergePointer(*a, *b)`.
- If `a` only → returns `*a` **verbatim** (keeps `VALID`, `mayBeNull = false`, etc.).
- If `b` only → returns `*b` **verbatim**.
- If neither → returns default `PointerInfo{}` (`state = UNKNOWN`, `targets = {}`, `mayBeNull = false`).

---

### 4.3 Full State Merge (`merge`)

#### Two-State Overload (`merge(const MemoryState& state1, const MemoryState& state2)`)

```text
Inputs:  state1, state2 (MemoryState)
Outputs: mergedState (MemoryState)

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

#### Vector Overload (`merge(const std::vector<MemoryState>& states)`)

- If `states.empty()`, returns `MemoryState{}`.
- Initializes `mergedState = states.front()`.
- Loops `i = 1 .. states.size() - 1`: `mergedState = merge(mergedState, states[i])`.

---

### 4.4 Algebraic Properties, Lattice Observations, and Complexity

1. **Idempotence:** `merge(S, S) == S` (via `stateEqual`) holds for all valid `MemoryState` values.
2. **Commutativity:** For all keys present in both `S1` and `S2`, `mergeAllocation` and `mergePointer` are commutative, and one-sided keys produce identical map entries regardless of operand order.
3. **Non-monotonicity / precision loss on `UNKNOWN`:** `mergeAllocation(UNKNOWN, LIVE)` yields `MAYBE_FREED` rather than `UNKNOWN`. If `UNKNOWN` is intended as the lattice top ($\top$), joining with `UNKNOWN` should yield `UNKNOWN`, not `MAYBE_FREED`.
4. **Optimistic one-sided join:** If pointer `p` is initialized on branch 1 (`VALID`) and never defined on branch 2 (absent from `state2.pointers`), `merge` keeps `p` as `VALID` with `mayBeNull = false`, instead of widening to `UNKNOWN` / `mayBeNull = true`.
5. **Cross-branch `AllocationId` collision hazard:** If `state0` has `nextAllocationId = 1`, and branch 1 and branch 2 independently execute `createAllocation()`, both allocate `id = 1`. When merged, `merge(state1, state2)` conflates two distinct heap allocations into one `AllocationInfo` with `id = 1`!
6. **Complexity:**
   - Binary `merge`: $O(A + P + \sum |targets|)$ average time and space (where $A = |allocations_1| + |allocations_2|$, $P = |pointers_1| + |pointers_2|$).
   - Vector `merge` over $k$ states: $O(k \cdot (A + P + \sum |targets|))$ average time because each step creates a new `MemoryState` copy.

---

## 5. Public API and Interfaces

Declared in `compiler/tkc_static_analysis/safetifier/state/memory_state_merging.h`:

| Method | Signature |
|---|---|
| `merge` (2-way) | `static MemoryState merge(const MemoryState& state1, const MemoryState& state2)` |
| `merge` (N-way) | `static MemoryState merge(const std::vector<MemoryState>& states)` |
| `mergePointer` (value) | `static PointerInfo mergePointer(const PointerInfo& a, const PointerInfo& b)` |
| `mergePointer` (optional) | `static PointerInfo mergePointer(const std::optional<PointerInfo>& a, const std::optional<PointerInfo>& b)` |
| `mergeAllocation` (value) | `static AllocationInfo mergeAllocation(const AllocationInfo& a, const AllocationInfo& b)` |
| `mergeAllocation` (optional) | `static AllocationInfo mergeAllocation(const std::optional<AllocationInfo>& a, const std::optional<AllocationInfo>& b)` |

---

## 6. Examples and Usage Scenarios

### 6.1 Conditional `free` + Conditional `nullptr`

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

## 7. Limitations and Verified Defects

1. **`UNKNOWN` + `LIVE` / `FREED` collapses to `MAYBE_FREED`** instead of `UNKNOWN`.
2. **One-sided `std::optional` overloads are optimistic** (no widening for uninitialized-on-one-branch pointers).
3. **Uninitialized `AllocationInfo::id`** returned by `mergeAllocation(std::nullopt, std::nullopt)`.
4. **No `AllocationId` disambiguation across branches** (independent `createAllocation()` calls collide on the same ID).
5. **No `borrowState` merging** (does not handle `safetifier/borrow/MemoryModel/state.h`).
6. **Repeated full copies in vector `merge`** (left-fold copies entire `MemoryState` $k-1$ times).
7. **Zero unit tests** under `tests/`.

---

**Related:** [Safetifier Index](index.md) · [Memory State](memory-state.md) · [SAIR Dataflow and Solver](sair/dataflow-and-solver.md) · [SAIR UAF Analysis](sair/uaf-analysis.md) · [Verified Issues](../development/verified-issues.md)
