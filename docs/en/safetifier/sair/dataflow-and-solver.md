# SAIR — Dataflow Analysis and Fixed-Point Solver

**Language:** English | [Українська](../../../uk/safetifier/sair/dataflow-and-solver.md)

---

## 1. Introduction

**Location:** `compiler/tkc_static_analysis/safetifier/sair/cfg/analysis/`

| File | Lines | Primary Responsibility |
|---|---|---|
| `cfg.h` | 96 | Declarations for `cfgBuild` and `dataflowAnalysis` |
| `dataflow/dataflow.cxx` | 327 | CFG traversal queries (`getSuccessors`, `getPredecessors`, `EntryBlock`, `ExitBlocks`, BFS `getReachableBlocks`, DFS `reversePostOrder`) |
| `dataflow/dataflowstate.cxx` | 196 | Block `in`/`out` `MemoryState` accessors, `cloneState`, and structural equality (`stateEqual`) |
| `dataflow/transferFunctions.cxx` | 490 | `transferInstruction`, `transferBlock`, and five standalone unused `transfer*` methods |
| `dataflow/solver/solver.hxx` | 27 | `DataFlowSolver` class declaration |
| `dataflow/solver/solver.cxx` | 145 | Iterative worklist fixed-point solver (`solve`, `mergePredecessors`, `enqueueSuccessors`) |

**CMake target:** `tkc_sftr_sair`  
**Umbrella header:** `include/sair.hxx` (exposes `cfg.h` and `solver.hxx`)

This subsystem is the forward dataflow engine of **SAIR** (*Semantic Analysis for Intermediate Representation*). It executes exclusively over a `cfg::control_flow_graph` referencing an `IRFunction` and propagates abstract `MemoryState` values defined by **Safetifier** (`safetifier/state/`). It has zero dependency on the frontend AST, lexer, parser, or frontend `semantic::analyzer`.

---

## 2. Purpose and Responsibilities

The dataflow subsystem separates four distinct algorithmic responsibilities:

1. **Graph Query Layer (`dataflow.cxx`):**
   - Resolve validated successor and predecessor block IDs from edge ID lists.
   - Identify graph entry and exit blocks.
   - Compute reachable blocks (breadth-first search) and reverse postorder (depth-first search) for efficient forward iteration.

2. **State Management Layer (`dataflowstate.cxx`):**
   - Safely read and write per-block optional entry (`in`) and exit (`out`) `MemoryState` snapshots stored inside `cfg::control_flow_graph::analysis.blocks`.
   - Clone `MemoryState` snapshots by value so mutations never alias across blocks.
   - Determine structural equality between two `MemoryState` values for fixed-point convergence checks.

3. **Transfer Function Layer (`transferFunctions.cxx`):**
   - Compute the post-instruction abstract `MemoryState` for a single `IRInstruction`.
   - Sequentially fold an entire IR `BasicBlock` from its entry state to produce its exit state.
   - Host five additional standalone transfer helpers (`transferAllocation`, `transferDeallocation`, `transferAssignment`, `transferPointerAssignment`, `transferReference`) that are **not** currently invoked by `transferInstruction` or `DataFlowSolver`.

4. **Fixed-Point Solver Layer (`solver.{hxx,cxx}`):**
   - Orchestrate forward chaotic iteration over reachable basic blocks using a deduplicated FIFO `cfg::worklist`.
   - Merge predecessor exit states using `MemoryStateMerger::merge`.
   - Keep the entry block's boundary condition pinned to `initialState`.
   - Re-enqueue successor blocks whenever a block's exit state changes.

### What This Subsystem Is **Not** Responsible For

- It does **not** emit diagnostics or classify UAF/double-free violations (that belongs to [`analyzeUAF`](uaf-analysis.md)).
- It does **not** detect memory leaks (`LIVE` allocations remaining at exit blocks).
- It does **not** build CFG nodes or edges (that belongs to [`cfgBuild`](cfg-engine-and-builder.md)).
- It does **not** modify `IRFunction` or any `IRInstruction`.
- It does **not** map source-level variable names to `VariableId` (it directly reuses `IRValue::id` as `VariableId`).

---

## 3. Architecture

### 3.1 Subsystem Interactions

```mermaid
flowchart TD
    IR["IRFunction / BasicBlock / IRInstruction\n(compiler/tkc_ir_middleend/ir/ir.hxx)"] --> TB["dataflowAnalysis::transferBlock()"]
    CFG["cfg::control_flow_graph\n(blocks, edges, entry, analysis)"] --> Q["Graph Queries\n(dataflow.cxx)"]
    CFG --> SM["State Accessors\n(dataflowstate.cxx)"]
    MS["MemoryState\n(safetifier/state/memory_state.h)"] --> SM
    MS --> TI["transferInstruction()"]
    MSM["MemoryStateMerger::merge()\n(safetifier/state/memory_state_merging.h)"] --> MP["DataFlowSolver::mergePredecessors()"]
    WL["cfg::worklist\n(queue + unordered_set)"] --> SOL["DataFlowSolver::solve()"]

    SOL --> Q
    SOL --> MP
    SOL --> SM
    SOL --> TB
    TB --> TI
    SOL --> ENQ["DataFlowSolver::enqueueSuccessors()"]
    ENQ --> WL
```

### 3.2 Class Design and Statelessness

Both `dataflowAnalysis` and `DataFlowSolver` are **completely stateless** classes (no member fields). Every method takes `graph`, `block`, `instruction`, or `MemoryState` explicitly as arguments. Consequently:

- `DataFlowSolver::enqueueSuccessors`, `mergePredecessors`, and `solve` each instantiate a temporary local `dataflowAnalysis analysis;` object on the stack.
- No state leaks between consecutive calls on the same `DataFlowSolver` or `dataflowAnalysis` instance; all persistent analysis outputs live strictly inside `graph.analysis.blocks`.

### 3.3 Storage of Analysis Results Inside the CFG

```cpp
// In sair/cfg/engine/cfg.hxx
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

Key ownership invariants:
- `graph.analysis.blocks` owns every stored `MemoryState` snapshot by value.
- `DataFlowSolver::solve()` unconditionally calls `graph.analysis.blocks.clear()` at startup, destroying all prior analysis results.
- Entry block `entry` always receives `in = initialState` on every iteration it is popped from the worklist.
- Non-entry blocks receive `in = mergePredecessors(graph, current)` before transfer.
- Unreachable blocks are **never inserted** into `graph.analysis.blocks`.

### 3.4 Forward Fixed-Point Solver Control Flow

```mermaid
flowchart TD
    START(["solve(graph, initialState)"]) --> EMPTY{"graph.blocks.empty()?"}
    EMPTY -- Yes --> ERR1["throw logic_error:\n'DataFlow: empty CFG'"]
    EMPTY -- No --> ENT["entry = EntryBlock(graph)"]
    ENT --> CLR["graph.analysis.blocks.clear()"]
    CLR --> RPO["order = reversePostOrder(graph, entry)"]
    RPO --> INITIN["setEntryState(graph, entry, initialState)"]
    INITIN --> SEED["push every id in order into worklist"]
    SEED --> LOOP{"!worklist.empty()?"}
    LOOP -- No --> DONE(["return (fixed point reached)"])
    LOOP -- Yes --> POP["current = worklist.pop()"]
    POP --> ISENT{"current == entry?"}
    ISENT -- Yes --> IN_INIT["newIn = initialState"]
    ISENT -- No --> IN_MRG["newIn = mergePredecessors(graph, current)"]
    IN_INIT --> OLD["oldOut = blocks[current].out.value_or(MemoryState{})"]
    IN_MRG --> OLD
    OLD --> SETIN["setEntryState(graph, current, newIn)"]
    SETIN --> FIND{"find block with id == current"}
    FIND -- Not found --> ERR2["throw logic_error:\n'DataFlow: block missing'"]
    FIND -- Found --> XFER["newOut = transferBlock(graph, *blockIt, newIn)"]
    XFER --> EQ{"stateEqual(oldOut, newOut)?"}
    EQ -- True --> LOOP
    EQ -- False --> SETOUT["setExitState(graph, current, newOut)"]
    SETOUT --> ENQ["enqueueSuccessors(graph, current, worklist)"]
    ENQ --> LOOP
```

---

## 4. Internal Implementation

### 4.1 Graph Queries (`dataflow/dataflow.cxx`)

#### 4.1.1 `getSuccessors(graph, id)` and `getPredecessors(graph, id)`

Both methods mirror each other symmetrically and perform defensive runtime consistency verification on every call:

1. **Block existence check:** uses `std::find_if` over `graph.blocks` comparing `block.id == id`. Throws `std::out_of_range("CFG: block ID does not exist")` if missing.
2. **Edge list iteration:** loops through `blockIt->successors` (or `blockIt->predecessors`), containing `cfg::edgeId` values.
3. **Edge lookup:** uses `std::find_if` over `graph.edges` comparing `edge.id == edgeId`. Throws `std::logic_error("CFG: successor edge does not exist")` (or `"CFG: predecessor edge does not exist"`).
4. **Origin/destination consistency:**
   - `getSuccessors` requires `currentEdge.from == id`, else throws `std::logic_error("CFG: invalid successor edge origin")`.
   - `getPredecessors` requires `currentEdge.to == id`, else throws `std::logic_error("CFG: invalid predecessor edge destination")`.
5. **Opposite endpoint existence check:** scans `graph.blocks` again via `std::find_if` for `currentEdge.to` (or `currentEdge.from`). Throws `std::logic_error("CFG: edge points to nonexistent block")` (or `"CFG: edge comes from nonexistent block"`).
6. **Deduplication while preserving first-seen order:** maintains `std::unordered_set<cfg::blockId> visited`. Appends the neighbor to `result` only when `visited.insert(neighbor).second` is `true`.

**Edge case:** If a block has both a `TRUE_BRANCH` edge and a `FALSE_BRANCH` edge pointing to the same target block (e.g., an empty `if` branch lowered to `br %c, bb1, bb1`), `getSuccessors` returns `[bb1]` only once.

**Complexity:** Let $V = |\text{blocks}|$, $E = |\text{edges}|$, and $d(u)$ be the out-degree (or in-degree) of block $u$. Each call performs one $O(V)$ block lookup plus $d(u)$ pairs of $O(E) + O(V)$ linear scans, yielding **$O(V + d(u) \cdot (V + E))$** time and **$O(d(u))$** auxiliary space.

#### 4.1.2 `EntryBlock(graph)` and `ExitBlocks(graph)`

- `EntryBlock(graph)`:
  - Throws `std::logic_error("CFG: cannot get entry block from empty graph")` if `graph.blocks.empty()`.
  - Searches `graph.blocks` for `block.id == graph.entry`. Throws `std::logic_error("CFG: entry block ID does not exist")` if missing.
  - Returns `entryIt->id`.
  - Complexity: $O(V)$.
- `ExitBlocks(graph)`:
  - Throws `std::logic_error("CFG: cannot get exit blocks from empty graph")` if `graph.blocks.empty()`.
  - Appends every `block.id` where `block.successors.empty()`.
  - **Edge case:** An infinite loop with no `RET` yields an empty vector (not an error). Unreachable blocks ending in `RET` **are** included because reachability is not checked.
  - Complexity: $O(V)$.

#### 4.1.3 `getReachableBlocks(graph, entry)` (BFS)

```text
Inputs:  graph (control_flow_graph), entry (blockId)
Outputs: reachable (vector<blockId> in BFS discovery order)

1. Verify entry exists in graph.blocks; else throw std::out_of_range("CFG: entry block does not exist")
2. visited = { entry }
3. queue   = [ entry ]
4. reachable = []
5. while queue is not empty:
6.     current = queue.pop_front()
7.     reachable.append(current)
8.     for successor in getSuccessors(graph, current):
9.         if successor not in visited:
10.            visited.insert(successor)
11.            queue.push_back(successor)
12. return reachable
```

**Invariants:**
- Every vertex in `reachable` appears at most once.
- Every vertex pushed into `queue` is marked in `visited` at push time, never at pop time, preventing duplicate queue entries.
- Vertices are ordered by shortest unweighted edge distance from `entry`.

#### 4.1.4 `reversePostOrder(graph, entry)` (DFS)

```text
Inputs:  graph (control_flow_graph), entry (blockId)
Outputs: order (vector<blockId> in reverse postorder from entry)

1. Verify entry exists in graph.blocks; else throw std::out_of_range("CFG: entry block does not exist")
2. visited   = {}
3. postOrder = []
4. function visit(current):
5.     if visited.insert(current).second == false:
6.         return
7.     for successor in getSuccessors(graph, current):
8.         visit(successor)
9.     postOrder.append(current)
10. visit(entry)
11. reverse(postOrder)
12. return postOrder
```

**Why RPO matters:** On acyclic CFGs, every predecessor of a block `b` appears before `b` in RPO, allowing a single forward pass of `DataFlowSolver` to reach the fixed point. On cyclic CFGs, RPO orders loop headers before loop bodies, minimizing redundant iterations across back-edges.

**Edge case:** Deep linear CFGs can overflow the C++ call stack because `visit` is recursive rather than iterative.

**Complexity (both BFS and RPO):** Summing `getSuccessors` cost over all reachable vertices gives **$O(V^2 + E \cdot (V + E))$** worst-case time and **$O(V)$** auxiliary space.

---

### 4.2 State Accessors and Equality (`dataflow/dataflowstate.cxx`)

#### 4.2.1 Accessors

| Method | Missing `block.id` in `graph.blocks` | Missing `block.id` in `analysis.blocks` | Empty `std::optional<MemoryState>` | Action |
|---|---|---|---|---|
| `getEntryState(graph, id)` | `out_of_range("CFG: block ID does not exist")` | `logic_error("Dataflow: block state does not exist")` | `logic_error("Dataflow: entry state is not initialized")` | Returns copy `*stateIt->second.in` |
| `getExitState(graph, id)` | `out_of_range("CFG: block ID does not exist")` | `logic_error("Dataflow: block state does not exist")` | `logic_error("Dataflow: exit state is not initialized")` | Returns copy `*stateIt->second.out` |
| `setEntryState(graph, id, state)` | `out_of_range("CFG: block ID does not exist")` | Default-inserts entry | Overwrites | Assigns `blockState.in = cloneState(state)` |
| `setExitState(graph, id, state)` | `out_of_range("CFG: block ID does not exist")` | Default-inserts entry | Overwrites | Assigns `graph.analysis.blocks[id].out = cloneState(state)` |

#### 4.2.2 `cloneState(const MemoryState& state)`

Simply returns `MemoryState(state)` (standard deep copy of `allocations` map, `pointers` map, each `targets` `std::unordered_set<AllocationId>`, and `nextAllocationId`). Cost: $O(A + P + \sum |targets|)$.

#### 4.2.3 `stateEqual(const MemoryState& state1, const MemoryState& state2)`

Exact structural comparison algorithm:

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

**Important subtlety:** Comparing `nextAllocationId` means two states with identical allocation records and pointer maps are treated as **unequal** if one called `createAllocation()` more times than the other (which interacts critically with loop convergence — see §4.6).

**Complexity:** $O(A + P + \sum |targets|)$ average time, $O(1)$ extra space.

---

### 4.3 Primary Transfer Functions (`dataflow/transferFunctions.cxx`)

#### 4.3.1 `transferBlock(graph, block, state)`

1. Checks `graph.function != nullptr`; else throws `std::logic_error("Dataflow: CFG has no associated IR function")`.
2. Checks that `block.id` exists in `graph.blocks`; else throws `std::out_of_range("Dataflow: basic block does not exist in CFG")`.
3. Checks `block.id < graph.function->blocks.size()`; else throws `std::out_of_range("Dataflow: CFG block ID has no corresponding IR block")`.
4. Clones `state` into `currentState`.
5. Iterates through every `IRInstruction` in `graph.function->blocks[block.id].instructions` sequentially, updating `currentState = transferInstruction(instruction, currentState)`.
6. Returns `currentState`.

**Performance note:** Each instruction call in the loop copies `currentState` by value (`MemoryState nextState = state;`), so a block with $k$ instructions performs $k + 1$ deep copies of the entire `MemoryState`.

#### 4.3.2 `transferInstruction(instruction, state)` — Complete Opcode Matrix

| `IRcode` | Precondition checked | State mutation on `nextState` | Notes / Edge cases |
|---|---|---|---|
| `ALLOC` | `result.has_value() && result->type == PTR && operands.size() == 1` | `id = createAllocation()`; `bindPointer(result->id, id)`; `allocations[id].owner = result->id` | Does **not** verify `operands[0]` is an integer size; silently becomes no-op if guard fails |
| `FREE` | `operands.size() == 1 && operands[0].type == PTR` | Looks up `pointer = getPointer(operands[0].id)`: if null, `state == NULLPTR`, or `targets.empty()` → no-op. If `targets.size() == 1 && state == VALID && !mayBeNull` → calls `freeAllocation(*targets.begin())`. Otherwise sets every `LIVE` allocation in `targets` to `MAYBE_FREED`. | Ignores `FreeResult` return value (double-free / not-heap / escaped silently discarded here) |
| `LOAD` | `result.has_value() && result->type == PTR` | `pointers.insert_or_assign(result->id, PointerInfo{})` | Resets loaded pointer to `{UNKNOWN, {}, false}` because `MemoryState` does not track memory contents |
| `CALL` | `result.has_value() && result->type == PTR` | `pointers.insert_or_assign(result->id, PointerInfo{})` | Returned pointer is unknown; **passed pointer arguments are NOT marked `ESCAPED` or invalidated!** |
| `ADD`, `SUB`, `MUL`, `DIV` | *(none)* | No-op | Arithmetic does not alter abstract heap state |
| `STORE` | *(none)* | No-op | Storing a pointer into memory does **not** track aliasing or update memory contents |
| `RET` | *(none)* | No-op | Terminators do not modify state |
| `JMP`, `BR` | *(none)* | No-op | Control-flow edges are handled by `DataFlowSolver` |
| `CONST` | *(none)* | No-op | Note: does not mark a constant null pointer if one were represented |

#### 4.3.3 Exact `FREE` Branch Decision Table in `transferInstruction`

| `pointer` exists? | `pointer->state` | `targets.size()` | `mayBeNull` | Effect on `allocations` |
|---|---|---|---|---|
| No | — | — | — | No-op |
| Yes | `NULLPTR` | any | any | No-op |
| Yes | any != `NULLPTR` | `0` | any | No-op |
| Yes | `VALID` | `1` | `false` | Calls `freeAllocation(id)` (`LIVE → FREED`, `owner = 0`; `FREED/MAYBE_FREED/ESCAPED` unchanged) |
| Yes | `VALID` | `1` | `true` | `LIVE → MAYBE_FREED` (non-`LIVE` unchanged) |
| Yes | `DANGLING` / `UNKNOWN` | `1` | any | `LIVE → MAYBE_FREED` (non-`LIVE` unchanged) |
| Yes | any != `NULLPTR` | `≥ 2` | any | For each `id` in `targets`: if `allocations[id].state == LIVE`, set to `MAYBE_FREED` |

---

### 4.4 Standalone Unused Transfer Helpers (`dataflow/transferFunctions.cxx`)

Five additional public methods exist on `dataflowAnalysis` in `cfg.h` and `transferFunctions.cxx`. **None of them are called anywhere in the repository** (neither by `transferInstruction` nor by `DataFlowSolver`). Contributors must not assume their logic is active during solving.

#### 4.4.1 `transferAllocation(instruction, state)` (lines 207–238)

- Clones `state` up front.
- Checks: `opcode == ALLOC`, `result.has_value()`, `result->type == PTR`.
- **Difference from `transferInstruction`:** does **not** check `instruction.operands.size() == 1`.
- Calls `createAllocation()`, checks return of `bindPointer(result.id, allocationId)`, and sets `allocation->second.owner = result.id`.

#### 4.4.2 `transferDeallocation(instruction, state)` (lines 242–324)

- Checks: `opcode == FREE`, `operands.size() == 1`, `operands[0].type == PTR`.
- Looks up `pointer = state.getPointer(pointerID)` (note: queries original `state`, not `newState`).
- If `!pointer` or (`pointer->state == NULLPTR && pointer->targets.empty()`) or `pointer->targets.empty()` → returns `newState`.
- If `targets.size() == 1`:
  - If `pointer->mayBeNull`: transitions `LIVE → MAYBE_FREED` and returns.
  - Else: calls `newState.freeAllocation(allocationID)` (regardless of whether `pointer->state == VALID`, `DANGLING`, or `UNKNOWN`!).
- If `targets.size() > 1`: transitions every `LIVE` target allocation to `MAYBE_FREED`.
- **Difference from `transferInstruction`:**
  - Checks `pointer->state == NULLPTR && pointer->targets.empty()` rather than just `pointer->state == NULLPTR`.
  - When `targets.size() == 1 && !mayBeNull`, calls `freeAllocation()` even if `pointer->state == UNKNOWN`.

#### 4.4.3 `transferAssignment(instruction, state)` (lines 327–365)

- Checks: `opcode == STORE`, `operands.size() == 2`, `operands[0].type == PTR`, `operands[1].type == PTR`.
- Treats `operands[0]` as `destinationID` and `operands[1]` as `sourceID`.
- Self-assignment (`dst == src`) is a no-op.
- Erases stale `newState.pointers[destinationID]`, then calls `newState.copyPointer(destinationID, sourceID)`.
- **Edge case:** In `IRBuilder::emitStore(address, value)`, `operands[0]` is the **memory address** being written to, not a pointer variable ID being rebound directly. If `sourceID` is untracked, `pointers.erase(destinationID)` still runs, discarding the old pointer state without inserting `UNKNOWN`.

#### 4.4.4 `transferPointerAssignment(instruction, state)` (lines 368–423)

- Does **not** inspect `instruction.opcode`.
- Requires `result.has_value()`, `result->type == PTR`, `operands.size() == 1`, `operands[0].type == PTR`.
- Self-assignment (`dst == src`) is a no-op.
- Calls `newState.copyPointer(dst, src)`. If it returns `false` (`src` untracked), inserts default `PointerInfo{state = UNKNOWN}` under `dst` via `insert_or_assign`.

#### 4.4.5 `transferReference(instruction, state)` (lines 426–478)

- **Byte-for-byte identical logic** to `transferPointerAssignment` (only variable name differs: `unknownReference` vs `unknownPointer`).

---

### 4.5 Solver Helpers (`dataflow/solver/solver.cxx`)

#### 4.5.1 `enqueueSuccessors(graph, block, worklist)`

Creates a temporary `dataflowAnalysis`, calls `getSuccessors(graph, block)`, and pushes each successor ID into `worklist` (which ignores IDs already in `inQueue`).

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

**Important edge case:** Predecessors that have not yet produced an `out` state are silently skipped rather than treated as bottom ($\bot$). While normally harmless on acyclic graphs evaluated in RPO, it interacts with the empty-exit-state bug described below.

---

### 4.6 Concrete Execution Traces

#### Trace A — Converging Diamond CFG (Terminates Cleanly)

Suppose a function has 4 blocks:
- `B0`: `%sz = CONST 8; %p = ALLOC %sz; BR %c, B1, B2`
- `B1`: `FREE %p; JMP B3`
- `B2`: `JMP B3`
- `B3`: `RET`

| Step | Popped block | `newIn` | `oldOut` | `newOut` | `stateEqual`? | Action |
|---|---|---|---|---|---|---|
| 1 | `B0` | `{}` | `{}` | `alloc[1]=LIVE(owner=1), ptr[1]={VALID,{1}}, next=2` | `false` | Set `B0.out`; enqueue `B1, B2` |
| 2 | `B1` | `alloc[1]=LIVE, ptr[1]=VALID` | `{}` | `alloc[1]=FREED(owner=0), ptr[1]={VALID,{1}}, next=2` | `false` | Set `B1.out`; enqueue `B3` |
| 3 | `B2` | `alloc[1]=LIVE, ptr[1]=VALID` | `{}` | `alloc[1]=LIVE(owner=1), ptr[1]={VALID,{1}}, next=2` | `false` | Set `B2.out`; enqueue `B3` |
| 4 | `B3` | `merge(B1.out, B2.out)` → `alloc[1]=MAYBE_FREED(owner=0), ptr[1]={VALID,{1}}, next=2` | `{}` | same as `newIn` | `false` | Set `B3.out`; no successors |

Result at `B3.in`: `allocations[1].state == MAYBE_FREED`, accurately representing the path-sensitive uncertainty! Notice also `pointers[1].state` stays `VALID` in `B1.out` and `B3.in`, while `getPointerState(1)` returns `DANGLING` in `B1.out` and `UNKNOWN` in `B3.in`.

#### Trace B — Loop Containing `ALLOC` (Verified Non-Termination!)

Suppose:
- `B0`: `JMP B1`
- `B1`: `%p = ALLOC %sz; BR %c, B1, B2`
- `B2`: `RET`

| Iteration | Popped | `newIn.nextAllocationId` | `newOut.nextAllocationId` | `newOut.allocations` size | `stateEqual(oldOut, newOut)` |
|---|---|---|---|---|---|
| 1 | `B1` | `1` (merged from `B0`, which had no `out`!) | `2` | `1` (`alloc[1]=LIVE`) | `false` → enqueue `B1, B2` |
| 2 | `B1` | `2` (merged from `B1.out`) | `3` | `2` (`alloc[1], alloc[2]`) | `false` → enqueue `B1, B2` |
| 3 | `B1` | `3` | `4` | `3` | `false` → enqueue `B1, B2` |
| $k$ | `B1` | $k$ | $k+1$ | $k$ | **`false` forever → infinite loop / OOM!** |

Because allocation sites are **not** abstracted per instruction/block (every execution of `ALLOC` calls `createAllocation()`, bumping `nextAllocationId`), `DataFlowSolver::solve()` diverges on any reachable loop containing `ALLOC`.

#### Trace C — Empty Output Block Bug

Suppose `B0` contains only `JMP B1`, and `B1` contains only `RET`.
1. `solve()` sets `B0.in = MemoryState{}` and pushes `B0, B1`.
2. Pop `B0`: `newIn = MemoryState{}`, `oldOut = blocks[B0].out.value_or(MemoryState{}) = MemoryState{}`, `newOut = MemoryState{}`.
3. `stateEqual(oldOut, newOut)` evaluates to **`true`**.
4. `setExitState(graph, B0, newOut)` is **skipped** → `graph.analysis.blocks[B0].out` remains `std::nullopt`!
5. Any subsequent caller of `dataflowAnalysis::getExitState(graph, B0)` throws `std::logic_error("Dataflow: exit state is not initialized")`.

---

## 5. Public API and Interfaces

### 5.1 `class dataflowAnalysis` (`safetifier/sair/cfg/analysis/cfg.h`)

| Method | Signature | Throws |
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
| `transferAllocation` | `MemoryState transferAllocation(const IRInstruction&, const MemoryState&)` | *(unused)* |
| `transferDeallocation` | `MemoryState transferDeallocation(const IRInstruction&, const MemoryState&)` | *(unused)* |
| `transferAssignment` | `MemoryState transferAssignment(const IRInstruction&, const MemoryState&)` | *(unused)* |
| `transferPointerAssignment` | `MemoryState transferPointerAssignment(const IRInstruction&, const MemoryState&)` | *(unused)* |
| `transferReference` | `MemoryState transferReference(const IRInstruction&, const MemoryState&)` | *(unused)* |

### 5.2 `class DataFlowSolver` (`safetifier/sair/cfg/analysis/dataflow/solver/solver.hxx`)

| Method | Visibility | Signature | Throws |
|---|---|---|---|
| `solve` | `public` | `void solve(cfg::control_flow_graph& graph, const MemoryState& initialState)` | `logic_error`, `out_of_range` |
| `mergePredecessors` | `private` | `MemoryState mergePredecessors(const cfg::control_flow_graph& graph, cfg::blockId block)` | `out_of_range`, `logic_error` |
| `enqueueSuccessors` | `private` | `void enqueueSuccessors(const cfg::control_flow_graph& graph, cfg::blockId block, cfg::worklist& worklist)` | `out_of_range`, `logic_error` |

---

## 6. Examples and Usage Scenarios

```cpp
// Conceptual usage (requires fixing stale CMake/#include paths and cfg.hxx duplicate worklist)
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
// For p.id, joinIn.allocations has state == AllocationState::MAYBE_FREED
```

---

## 7. Limitations and Verified Defects

1. **Build blockers:** `dataflow.cxx`, `dataflowstate.cxx`, `transferFunctions.cxx`, and `solver.cxx` all include `"safetifier/cfg/analysis/cfg.h"` (or `.../solver/solver.hxx`) instead of `"safetifier/sair/cfg/analysis/..."`. See [Build System](../../development/build-system.md).
2. **Non-termination on loops with `ALLOC`:** Monotonically growing `nextAllocationId` prevents convergence in `DataFlowSolver::solve()`.
3. **Empty exit state omitted:** `oldOut` defaults to `MemoryState{}`, so blocks with empty `newOut` never call `setExitState`, causing `getExitState()` to throw.
4. **No alias/memory-content tracking:** `STORE` is a no-op in `transferInstruction`, and `LOAD`/`CALL` reset pointer results to `UNKNOWN`.
5. **No escape analysis on `CALL`:** Pointer arguments passed to calls are not marked `ESCAPED` or invalidated.
6. **Five disconnected `transfer*` helpers:** `transferAllocation`, `transferDeallocation`, `transferAssignment`, `transferPointerAssignment`, and `transferReference` are never invoked.
7. **Allocation-site conflation across branches:** Two distinct branches executing `ALLOC` starting from the same `nextAllocationId` generate identical `AllocationId` values and merge as if they were the same allocation.
8. **Quadratic-plus graph query cost:** Linear scans in `getSuccessors`/`getPredecessors` make traversal $O(V^2 + E(V + E))$ worst case.
9. **Recursive DFS stack risk:** `reversePostOrder()` can overflow the stack on very deep CFGs.
10. **Repeated deep state copies:** `transferBlock()` copies the full `MemoryState` for every instruction.
11. **Zero unit tests:** No tests exist under `tests/` for `dataflowAnalysis` or `DataFlowSolver`.
12. **Note on `dataflowstate.cxx` include:** Includes `"safetifier/state/memory_state_merging.h"` even though it never calls `MemoryStateMerger`.

---

**Related:** [SAIR Index](index.md) · [CFG Engine and Builder](cfg-engine-and-builder.md) · [Memory State](../memory-state.md) · [Memory State Merging](../memory-state-merging.md) · [UAF Analysis](uaf-analysis.md) · [Verified Issues](../../development/verified-issues.md)
