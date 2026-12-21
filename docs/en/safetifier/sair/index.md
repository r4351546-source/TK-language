# SAIR — Semantic Analysis for Intermediate Representation

**Language:** English | [Українська](../../../uk/safetifier/sair/index.md)

---

## 1. Introduction

**Location:** `compiler/tkc_static_analysis/safetifier/sair/`  
**Umbrella header:** `include/sair.hxx`  
**CMake targets:** `tkc_sftr_sair`, `tkc_sftr_uaf_analysis`

**SAIR** (*Semantic Analysis for Intermediate Representation*) is the IR-level static memory-analysis consumer built on top of **Safetifier**'s reusable memory model (`MemoryState`, `MemoryStateMerger`) and **IR Middleend**'s `IRFunction` / `IRInstruction` structures.

## 2. Conceptual Role vs. Verified Implementation

| Aspect | Conceptual role | Verified repository status |
|---|---|---|
| Distinction from frontend semantic analysis | Validates IR semantics/memory safety, separate from AST `semantic::analyzer` | Verified: operates strictly on `IRFunction` / `IRInstruction`, zero dependency on AST |
| Reuse of Safetifier library | Consumes `MemoryState` and `MemoryStateMerger` instead of duplicating memory model | Verified: `#include "safetifier/state/memory_state.h"` and `memory_state_merging.h` |
| CFG construction & graph queries | Builds CFG from `IRFunction`, computes predecessors/successors/reachability/RPO | Implemented (`cfgBuild`, `dataflowAnalysis`), **blocked by stale paths & duplicate `worklist` defs** |
| Dataflow fixed-point propagation | Propagates `MemoryState` across CFG blocks via transfer functions | Implemented (`DataFlowSolver`, `transfer*`), **limited opcodes (`LOAD`/`CALL`/`STORE` simplified)** |
| Use-After-Free / Double-Free analysis | Detects UAF and double-free on IR operations | Partial (`analyzeUAF`), **contains verified brace/fallthrough bugs** |
| Memory leak detection pass | Reports allocations left `LIVE` at exit blocks | **Not implemented** (only mentioned in comments/docs) |
| Unified SAIR pass runner / driver | Runs CFG → Solver → UAF → diagnostics over an `IRModule` | **Not implemented** |

## 3. Documents in This Section

| Document | Primary source files |
|---|---|
| [CFG Engine and Builder](cfg-engine-and-builder.md) | `cfg/engine/{cfg.hxx, edge.hxx}`, `cfg/analysis/{cfg.h, cfg.cpp}` |
| [Dataflow Analysis and Solver](dataflow-and-solver.md) | `cfg/analysis/dataflow/{dataflow.cxx, dataflowstate.cxx, transferFunctions.cxx, solver/solver.{hxx,cxx}}` |
| [UAF Analysis](uaf-analysis.md) | `analyses/uaf/{uaf_state.h, uaf_methods.h, uaf.cpp}` |

## 4. Verified Build Gaps in `sair/`

1. **`sair/CMakeLists.txt` stale paths:** lists `analysis/cfg.cpp` and `analysis/dataflow/...` instead of `cfg/analysis/cfg.cpp` and `cfg/analysis/dataflow/...`.
2. **`sair/CMakeLists.txt` missing subdirectory:** does **not** call `add_subdirectory(analyses)`, so `tkc_sftr_uaf_analysis` is never registered in the root build.
3. **Stale `#include` paths:** `cfg.cpp`, `dataflow.cxx`, `dataflowstate.cxx`, `transferFunctions.cxx`, and `solver.cxx` include `"safetifier/cfg/analysis/..."` instead of `"safetifier/sair/cfg/analysis/..."`.
4. **Duplicate inline definitions:** `cfg/engine/cfg.hxx` defines `cfg::worklist::push` and `cfg::worklist::empty` **twice** identically!
5. **Circular header include:** `cfg/engine/cfg.hxx` includes `"edge.hxx"`, and `edge.hxx` includes `"cfg.hxx"` (mitigated by `#pragma once`, fragile include order because `edge.hxx` uses `cfg::blockId` defined in `edge.hxx` and `cfg.hxx` uses `edge` and `blockId`).

---

**Related:** [Safetifier Index](../index.md) · [Memory State](../memory-state.md) · [IR Data Model](../../intermediate-representation/ir-data-model.md) · [Verified Issues](../../development/verified-issues.md)
