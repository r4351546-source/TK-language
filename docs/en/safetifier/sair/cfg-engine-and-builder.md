# SAIR — CFG Engine and Builder

**Language:** English | [Українська](../../../uk/safetifier/sair/cfg-engine-and-builder.md)

---

## 1. Introduction

**Location:** `compiler/tkc_static_analysis/safetifier/sair/cfg/engine/{cfg.hxx, edge.hxx}` and `cfg/analysis/{cfg.h, cfg.cpp}`  
**CMake target:** `tkc_sftr_sair`

The CFG subsystem wraps an `IRFunction` in an explicit directed graph of basic blocks and typed edges (`NORMAL`, `TRUE_BRANCH`, `FALSE_BRANCH`), attaching per-block optional `in`/`out` `MemoryState` slots for dataflow analysis.

## 2. Purpose and Responsibilities

- Define CFG graph types, edge kinds, per-block analysis state, and deduplicated FIFO `cfg::worklist`.
- Construct CFG vertices and edges directly from IR terminator instructions (`JMP`, `BR`, `RET`).
- Enforce graph integrity preconditions via exceptions.

## 3. Architecture

```mermaid
classDiagram
    class control_flow_graph {
        +const IRFunction* function
        +blockId entry
        +vector~basic_block~ blocks
        +vector~edge~ edges
        +analysis_state analysis
    }
    class basic_block {
        +blockId id
        +vector~edgeId~ predecessors
        +vector~edgeId~ successors
    }
    class edge {
        +edgeId id
        +blockId from
        +blockId to
        +edge_type type
    }
    class analysis_state {
        +unordered_map~blockId, block_memory_state~ blocks
    }
    class block_memory_state {
        +optional~MemoryState~ in
        +optional~MemoryState~ out
    }
    control_flow_graph *-- basic_block
    control_flow_graph *-- edge
    control_flow_graph *-- analysis_state
    analysis_state *-- block_memory_state
```

## 4. Internal Implementation

### 4.1 Core Types (`namespace cfg`)

- `blockId = uint32_t`, `edgeId = uint32_t`.
- `enum class edge_type { NORMAL, TRUE_BRANCH, FALSE_BRANCH }`.
- `struct worklist`: `std::queue<blockId> queue` + `std::unordered_set<blockId> inQueue`.
  - `push(id)`: enqueues only if `inQueue.insert(id).second` is `true` ($O(1)$ average deduplication).
  - `pop()`: throws `std::runtime_error("Worklist is empty")` if empty; pops front and erases from `inQueue`.
  - `empty() const`: returns `queue.empty()`.
  - **Verified compile defect:** `cfg/engine/cfg.hxx` defines `push` and `empty` **twice** identically (lines 64–81: `push` at lines 64 and 73; `empty` at lines 69 and 79), causing a redefinition compiler error.

### 4.2 `cfgBuild::build(const IRFunction* function)` (`cfg/analysis/cfg.cpp`)

1. Rejects `function == nullptr` (`std::invalid_argument`).
2. Rejects `function->blocks.empty()` (`std::logic_error`).
3. Rejects `function->blocks.size() > UINT32_MAX` (`std::overflow_error`).
4. Sets `graph.function = function`, `graph.entry = 0`.
5. Creates `function->blocks.size()` `cfg::basic_block` entries with sequential IDs `0..n-1`.
6. Calls `buildEdges(graph)` and returns `graph`.

### 4.3 `cfgBuild::buildEdges(graph)` and `addEdge(graph, from, to, type)`

1. Clears `graph.edges` and every block's `predecessors`/`successors`.
2. For each IR block `i`:
   - Verifies `graph.blocks[i].id == i` and `!irBlock.instructions.empty()`.
   - Inspects `terminator = irBlock.instructions.back()`:
     - `IRcode::JMP`: requires `targets.size() == 1`; adds `NORMAL` edge to `targets[0]`.
     - `IRcode::BR`: requires `targets.size() == 2`; adds `TRUE_BRANCH` edge to `targets[0]` and `FALSE_BRANCH` edge to `targets[1]`.
     - `IRcode::RET`: adds no outgoing edges.
     - Anything else: throws `std::logic_error("CFG: BasicBlock has no valid terminator")`.
3. `addEdge`: checks bounds (`from`, `to < blocks.size()`), deduplicates by linear scan over `(from, to, type)`, checks `edgeId` overflow, pushes edge, and appends `edgeId` to `blocks[from].successors` and `blocks[to].predecessors`.

**Complexity:** Building edges is $O(B + E^2)$ worst-case due to the linear duplicate check in `addEdge` (typically $E \le 2B$).

## 5. Public API and Interfaces

| Symbol | Header | Role |
|---|---|---|
| `cfg::blockId`, `cfg::edgeId`, `cfg::edge_type`, `cfg::edge` | `edge.hxx` | ID aliases and edge record |
| `cfg::block_memory_state`, `cfg::analysis_state`, `cfg::basic_block`, `cfg::control_flow_graph`, `cfg::worklist` | `cfg.hxx` | Graph and solver data structures |
| `cfgBuild::addEdge`, `cfgBuild::buildEdges`, `cfgBuild::build` | `cfg.h` | CFG construction |

## 6. Examples and Usage Scenarios

```cpp
cfgBuild builder;
cfg::control_flow_graph graph = builder.build(irFunction);
// irFunction must outlive graph and must not be moved/reallocated
```

## 7. Limitations

- **Duplicate `inline` definitions** of `cfg::worklist::push` and `cfg::worklist::empty` in `cfg/engine/cfg.hxx`.
- **Stale `#include` in `cfg.cpp`:** includes `"safetifier/cfg/analysis/cfg.h"` instead of `"safetifier/sair/cfg/analysis/cfg.h"`.
- **Missing `#include <vector>` and `<limits>`:** `cfg.hxx` uses `std::vector` and `cfg.cpp` uses `std::numeric_limits` without explicit includes.
- **Circular `#include` between `cfg.hxx` and `edge.hxx`.**
- **Non-owning `IRFunction*`:** Caller must keep `IRFunction` and its `blocks` stable.
- **No self-loop/unreachable-block pruning:** Unreachable IR blocks remain in `graph.blocks` (though `DataFlowSolver` seeds only reachable blocks from `entry`).

---

**Related:** [SAIR Index](index.md) · [Dataflow and Solver](dataflow-and-solver.md) · [IR Data Model](../../intermediate-representation/ir-data-model.md) · [Verified Issues](../../development/verified-issues.md)
