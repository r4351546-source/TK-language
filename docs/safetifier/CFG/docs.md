# Safetifier: Control-Flow Graph (CFG) Analysis


## 1. Purpose and scope

The CFG layer converts an `IRFunction` into a graph of basic blocks connected by control-flow edges. The dataflow utilities then provide graph traversal, per-block memory-state storage, and instruction/block transfer operations used by Safetifier's memory analysis.

The current code provides the **CFG construction and analysis primitives**. It does not yet provide a complete dataflow solver that repeatedly propagates and merges states until a fixed point is reached. See [Implementation status and limitations](#10-implementation-status-and-limitations).

### Component flow

```text
IRFunction
   |
   v
cfgBuild::build()  --->  control_flow_graph (blocks + edges + entry)
                                  |
                   +--------------+----------------+
                   |                               |
                   v                               v
          graph traversal                    block memory states
       (successors, reachability,             (IN / OUT)
                RPO)                               |
                                                   v
                                       transferInstruction() /
                                          transferBlock()
                                                   |
                                                   v
                                          MemoryState result

MemoryStateMerger is available as a separate merge utility; a fixed-point
solver that connects these pieces is not implemented yet.
```

## 2. Source layout

| File | Responsibility |
|---|---|
| [`cfg.h`](cfg.h) | Public declarations for `cfgBuild` and `dataflowAnalysis`. |
| [`cfg.cpp`](cfg.cpp) | CFG creation, edge creation, and terminator validation. |
| [`dataflow/dataflow.cxx`](dataflow/dataflow.cxx) | Successor/predecessor lookup, entry/exit lookup, reachability, and reverse postorder. |
| [`dataflow/dataflowstate.cxx`](dataflow/dataflowstate.cxx) | Reading, writing, cloning, and comparing per-block `MemoryState` values. |
| [`dataflow/transferFunctions.cxx`](dataflow/transferFunctions.cxx) | Instruction and block transfer functions, plus specialized transfer helpers. |
| [`../engine/cfg.hxx`](../engine/cfg.hxx) | CFG graph structures, per-block analysis-state storage, and the `worklist` container. |
| [`../engine/edge.h`](../engine/edge.h) | Edge identifiers, edge kinds, and the `edge` structure. |
| [`../../state/memory_state.h`](../../state/memory_state.h) | Allocation and pointer state model. |
| [`../../state/memory_state_merging.cpp`](../../state/memory_state_merging.cpp) | Merging of two memory-state snapshots. |
| [`../../../ir/ir.hxx`](../../../ir/ir.hxx) | IR instructions, values, basic blocks, and functions consumed by CFG construction. |

## 3. Graph model

The graph types are declared in namespace `cfg`.

### `cfg::control_flow_graph`

A graph contains:

- `function` — a non-owning pointer to the source `IRFunction`;
- `entry` — the entry block ID; currently initialized to `0`;
- `blocks` — CFG nodes, one for each IR basic block;
- `edges` — all control-flow edges;
- `analysis` — per-block `IN` and `OUT` memory states.

The `IRFunction` must remain alive while the graph or its transfer operations use `graph.function`, because the graph does not own or copy the IR function.

### `cfg::basic_block`

Each CFG block stores:

- `id` — its `blockId`;
- `predecessors` — IDs of incoming edges;
- `successors` — IDs of outgoing edges.

These lists contain **edge IDs**, not neighboring block IDs. Use `getPredecessors()` and `getSuccessors()` to obtain neighboring block IDs.

### `cfg::edge`

An edge stores an `edgeId`, its source block (`from`), its destination block (`to`), and its `edge_type`:

| Edge type | Meaning |
|---|---|
| `NORMAL` | An unconditional control-flow transition. |
| `TRUE_BRANCH` | The first target of a `BR` terminator. |
| `FALSE_BRANCH` | The second target of a `BR` terminator. |

Both `blockId` and `edgeId` are `uint32_t` aliases.

## 4. Building a CFG

The public entry point is:

```cpp
cfg::control_flow_graph cfgBuild::build(const IRFunction* function);
```

The builder performs the following steps:

1. Rejects a null function, a function with no basic blocks, and a block count that exceeds the supported `blockId` range.
2. Stores the source function pointer in the graph and sets `graph.entry = 0`.
3. Creates one CFG block for every IR block. The CFG block ID is the IR block's index in `function->blocks`.
4. Calls `buildEdges()` to derive the graph edges from the final instruction of each IR block.

### Terminator rules

`buildEdges()` reads `irBlock.instructions.back()` and uses that instruction as the block terminator.

| Final IR opcode | Required targets | Edges created |
|---|---:|---|
| `IRcode::JMP` | Exactly 1 | One `NORMAL` edge to `targets[0]`. |
| `IRcode::BR` | Exactly 2 | `TRUE_BRANCH` to `targets[0]`; `FALSE_BRANCH` to `targets[1]`. |
| `IRcode::RET` | No target required | No outgoing edge. |
| Any other opcode | — | Rejected as an invalid/missing terminator. |

There is no implicit fallthrough edge. A block must end with a supported terminator, and jump/branch targets are expected to be valid CFG block IDs.

Before rebuilding edges, `buildEdges()` clears the graph's existing edge vector and every block's predecessor/successor edge lists. `addEdge()` validates both endpoint IDs, avoids adding a duplicate edge with the same source, destination, and type, assigns the next edge ID, and updates both endpoint blocks' adjacency lists.

### Example

Suppose an IR function contains these blocks:

```text
Block 0: BR targets {1, 2}
Block 1: JMP targets {3}
Block 2: JMP targets {3}
Block 3: RET
```

The resulting CFG is:

```text
             true
        +------------> B1 --------+
        |                         |
       B0                         +----> B3 (exit)
        |                         |
        +------------> B2 --------+
             false
```

The corresponding edges are:

```text
B0 --TRUE_BRANCH-->  B1
B0 --FALSE_BRANCH->  B2
B1 --NORMAL------->  B3
B2 --NORMAL------->  B3
```

The entry block is `B0`. `B3` is an exit block because it has no successors.

## 5. CFG traversal and queries

All of these operations are methods of `dataflowAnalysis`.

### `getSuccessors(graph, id)`

1. Finds the requested CFG block.
2. Resolves each edge ID in the block's `successors` list against `graph.edges`.
3. Verifies that each edge starts at the requested block and points to an existing block.
4. Returns unique destination block IDs.

The return value contains block IDs, not edge objects. If two differently typed edges lead to the same destination, that destination is returned only once.

### `getPredecessors(graph, id)`

Works in the opposite direction: it resolves the block's incoming edge IDs, validates that each edge ends at the requested block, and returns unique source block IDs.

### `EntryBlock(graph)`

Returns `graph.entry` after verifying that the graph is not empty and that the entry ID identifies an existing block. The builder currently sets this value to `0`.

### `ExitBlocks(graph)`

Returns every CFG block whose `successors` list is empty. This is a structural definition: it does **not** verify that the corresponding IR terminator is `RET`. A disconnected block or another terminal block can also appear in this result.

### `getReachableBlocks(graph, entry)`

Uses breadth-first search (BFS):

1. Marks the requested starting block as visited and puts it in a queue.
2. Removes a block from the queue and appends it to the result.
3. Gets its successors and queues every successor that has not been visited.
4. Stops when the queue is empty.

The result is in BFS discovery order and contains only blocks reachable from the supplied `entry`.

### `reversePostOrder(graph, entry)`

Uses depth-first search (DFS). A block is marked visited before its successors are visited; it is appended to `postOrder` after all reachable successors have been processed. The method then reverses that vector and returns it.

The result is reverse postorder (RPO) for the subgraph reachable from `entry`. The implementation uses recursive DFS.

## 6. Per-block dataflow state

The graph stores analysis information using these structures:

```cpp
struct block_memory_state {
    std::optional<MemoryState> in;
    std::optional<MemoryState> out;
};

struct analysis_state {
    std::unordered_map<blockId, block_memory_state> blocks;
};
```

- `IN[B]` (`in`) is the memory state available at the beginning of block `B`.
- `OUT[B]` (`out`) is the memory state after processing block `B`.
- Both values are optional because a block's state may not have been initialized yet.

The following methods manage these values:

| Method | Behavior |
|---|---|
| `getEntryState(graph, id)` | Returns the block's `IN` state. Throws if the block/state is missing or `IN` is not initialized. |
| `getExitState(graph, id)` | Returns the block's `OUT` state. Throws if the block/state is missing or `OUT` is not initialized. |
| `setEntryState(graph, id, state)` | Stores a copy of the supplied state in `IN`. |
| `setExitState(graph, id, state)` | Stores a copy of the supplied state in `OUT`. |
| `cloneState(state)` | Returns a copy of `MemoryState`. |
| `stateEqual(a, b)` | Compares allocation IDs/counters and all tracked allocation and pointer fields. |

The setters clone the supplied state. The getters return `MemoryState` by value, so callers receive a copy rather than a mutable reference to the stored state.

## 7. Transfer functions and memory-state effects

### `transferInstruction(instruction, state)`

This is the currently active instruction dispatcher. It starts from a copy of the input state and applies the following behavior:

| IR opcode | Current behavior |
|---|---|
| `ALLOC` | Requires a pointer result and exactly one operand. Creates a heap allocation, binds the result pointer to it, and records the pointer as the allocation owner. |
| `FREE` | Requires exactly one pointer operand. If the pointer has one definite, valid, non-null target, that allocation is freed. If the target information is ambiguous, known live targets are marked `MAYBE_FREED`. Unknown pointers, pointers without targets, and null pointers do not change allocation state. |
| `LOAD` | If the result is a pointer, stores a default `PointerInfo` for it. Its target is therefore unknown. |
| `CALL` | If the result is a pointer, stores a default `PointerInfo` for it. The call's returned pointer target is not inferred. |
| `ADD`, `SUB`, `MUL`, `DIV`, `STORE`, `RET`, `JMP`, `BR`, `CONST` | Do not currently change the tracked allocation or pointer state in this dispatcher. |

A default-constructed `PointerInfo` has `PointerState::UNKNOWN`, an empty target set, and `mayBeNull == false`.

### `transferBlock(graph, block, state)`

Checks that the graph has an associated IR function and that the CFG block has a corresponding IR block. It clones the input state, processes the IR block's instructions in their stored order using `transferInstruction()`, and returns the resulting state.

### Specialized helper methods

The class also declares `transferAllocation()`, `transferDeallocation()`, `transferAssignment()`, `transferPointerAssignment()`, and `transferReference()`.

These are separate helper implementations. **The current `transferInstruction()` switch does not call these helpers.** In particular, the pointer-copy behavior in `transferAssignment()` is not currently activated by the `STORE` case in the main dispatcher. Do not assume that every helper is part of the active block-transfer path.

Their current individual behavior is:

| Helper | Current behavior when called directly |
|---|---|
| `transferAllocation()` | Handles `ALLOC` with a pointer result by creating an allocation, binding the result pointer, and recording its owner. |
| `transferDeallocation()` | Handles `FREE` for a pointer operand. A single definite target is freed; nullable or multiple possible targets are conservatively marked `MAYBE_FREED` when currently live. |
| `transferAssignment()` | Handles `STORE` with two pointer operands, treating operand `0` as the destination and operand `1` as the source. It removes stale destination information and copies the source pointer information. |
| `transferPointerAssignment()` | Expects a pointer result and one pointer operand. It copies source pointer information to the result; if the source is not tracked, the result becomes `UNKNOWN`. |
| `transferReference()` | Uses the same result-plus-one-pointer-operand shape to copy pointer information for a reference-like operation; an untracked source produces `UNKNOWN`. |

## 8. Merging memory states

`MemoryStateMerger::merge(a, b)` combines two `MemoryState` snapshots.

### Allocations

- If an allocation exists in both states and has the same state, that state is preserved.
- If either version is `ESCAPED`, the merged allocation is `ESCAPED`.
- Otherwise, differing allocation states are merged as `MAYBE_FREED`.
- The owner is preserved only when both owners match; otherwise it becomes `0`.
- `isHeap` is combined with logical AND.

### Pointers

- Equal pointer states are preserved; differing states become `UNKNOWN`.
- Possible allocation targets are combined using set union.
- `mayBeNull` is combined with logical OR and is also set when either input state is `NULLPTR`.

The merged `nextAllocationId` is the maximum of the two input counters.

**Important current behavior:** when an allocation or pointer exists in only one input state, the optional-value merge overload copies that existing value as-is. It does not automatically turn the one-sided value into `UNKNOWN` or `MAYBE_*`. This is the behavior of the current implementation and should be considered when designing the future join/fixed-point policy.

## 9. Worklist container

`cfg::worklist` contains a FIFO `std::queue<blockId>` and an `unordered_set` named `doned`.

- `push(id)` queues an ID only when inserting it into `doned` succeeds.
- `pop()` removes and returns the next queued ID; it throws if the queue is empty.
- `empty()` checks whether the queue is empty.

`doned` is not cleared when an ID is popped. Consequently, the same block cannot be queued a second time during the lifetime of the worklist object. This is a one-time deduplicating queue, not yet a re-enqueue-capable dataflow worklist.

## 10. Implementation status and limitations

The following distinctions are important when using or extending this code:

1. **CFG construction is implemented.** The builder creates one node per IR block and derives edges from `JMP`, `BR`, and `RET` terminators.
2. **Graph traversal utilities are implemented.** Successors, predecessors, entry/exit queries, BFS reachability, and RPO are available.
3. **Per-block state storage is implemented.** `IN`/`OUT` states can be set, retrieved, cloned, and compared.
4. **Instruction/block transfer primitives are implemented, but are partial.** The dispatcher currently handles allocation, deallocation, and unknown pointer results from `LOAD`/`CALL`; several specialized helpers are not wired into it.
5. **State merging is implemented as a separate utility.** The current merge behavior for values present on only one side is described above.
6. **A complete fixed-point solver is not present in the inspected CFG analysis files.** There is no orchestration routine that initializes states, merges predecessor `OUT` states into a block's `IN`, runs `transferBlock`, compares old/new states, and requeues successors until convergence.
7. **The current `worklist` cannot requeue a processed block.** Its `doned` set remembers every block ever pushed.
8. **CFG-specific CTest coverage is not registered in the current `CMakeLists.txt`.** The visible CTest target there is `lexer_test`.

Other current assumptions include:

- The entry block is the first IR block (`ID 0`).
- CFG block IDs correspond directly to indices in `IRFunction::blocks`.
- Control flow is represented by explicit `JMP` and `BR` targets; there is no implicit fallthrough handling.
- A `BR` has exactly two targets, with index `0` treated as true and index `1` as false.
- `LOAD` and pointer-returning `CALL` results are treated as unknown because the current memory model does not infer the loaded/callee-produced target.
- `ExitBlocks()` means “no outgoing CFG edges,” not necessarily “ends with `RET`.”

## 11. Basic usage

```cpp
#include "safetifier/CFG/analysis/cfg.h"

cfgBuild builder;
dataflowAnalysis analysis;

cfg::control_flow_graph graph = builder.build(&function);

const cfg::blockId entry = analysis.EntryBlock(graph);
const std::vector<cfg::blockId> successors =
    analysis.getSuccessors(graph, entry);
const std::vector<cfg::blockId> reachable =
    analysis.getReachableBlocks(graph, entry);
const std::vector<cfg::blockId> rpo =
    analysis.reversePostOrder(graph, entry);
```

This example builds and queries the graph. It does **not** run a complete memory-safety dataflow analysis to convergence.

## 12. Validation and errors

The implementation uses standard C++ exceptions to reject invalid inputs and inconsistent graph data. Examples include:

- `std::invalid_argument` for a null function or null graph function;
- `std::logic_error` for empty functions/blocks, inconsistent block counts or IDs, malformed terminators, invalid target counts, and missing initialized states;
- `std::out_of_range` for missing block IDs or unresolved graph references;
- `std::overflow_error` when the supported block/edge ID range is exceeded.

Callers should treat a failed CFG build as an invalid IR/CFG input rather than continuing with a partially valid graph.
