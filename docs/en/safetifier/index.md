# Safetifier (`compiler/tkc_static_analysis/safetifier/`)

**Language:** English | [Українська](../../uk/safetifier/index.md)

---

## 1. Purpose

**Safetifier** is TK Language's reusable static memory-safety analysis library. It provides:

- An abstract allocation and pointer memory model (`state/`).
- Control-flow path joining (`MemoryStateMerger`).
- Early header-only borrow-state scaffolding (`borrow/`).
- **SAIR** (`sair/`) — the IR-specific consumer that constructs CFGs from `IRFunction`, runs dataflow propagation over `MemoryState`, and checks instructions for Use-After-Free and Double-Free conditions.

> **Architectural distinction:** **Safetifier** is the reusable memory-safety analysis library (`state/`, future `borrow/`); **SAIR** (*Semantic Analysis for Intermediate Representation*) is the IR-level analysis consumer that reuses `MemoryState` and `MemoryStateMerger` rather than duplicating the memory model. In the current repository tree, `sair/` is physically nested inside `compiler/tkc_static_analysis/safetifier/sair/`.

## 2. Documents in This Section

| Document | Scope | CMake target |
|---|---|---|
| [Memory State](memory-state.md) | `AllocationId`, `VariableId`, `FreeResult`, `AllocationState`, `PointerState`, `AllocationInfo`, `PointerInfo`, `MemoryState` | `tkc_sftr_state` |
| [Memory State Merging](memory-state-merging.md) | `MemoryStateMerger` lattice rules and `std::optional` overloads | `tkc_sftr_state` |
| [Borrow Model (Scaffolding)](borrow-model.md) | `borrow/MemoryModel/state.h` (`BorrowKind`, `BorrowInfo`, `borrowState`, `state`) | Not in CMake |
| [SAIR — Overview](sair/index.md) | SAIR role, actual implementation boundary, umbrella header `include/sair.hxx`, build gaps | `tkc_sftr_sair` |
| [SAIR — CFG Engine and Builder](sair/cfg-engine-and-builder.md) | `cfg::*`, `edge`, `worklist`, `cfgBuild` | `tkc_sftr_sair` |
| [SAIR — Dataflow and Solver](sair/dataflow-and-solver.md) | `dataflowAnalysis`, reachability/RPO, transfer functions, `DataFlowSolver` | `tkc_sftr_sair` |
| [SAIR — UAF Analysis](sair/uaf-analysis.md) | `UAFResult`, `FreeInfo`, `UAFDiagnostic`, `analyzeUAF` | `tkc_sftr_uaf_analysis` |

## 3. High-Level Architecture

```mermaid
flowchart TD
    STATE["safetifier/state\n(MemoryState, MemoryStateMerger)"] --> SAIR_CFG["safetifier/sair/cfg\n(CFG + Dataflow + DataFlowSolver)"]
    STATE --> SAIR_UAF["safetifier/sair/analyses/uaf\n(analyzeUAF)"]
    STATE --> BORROW["safetifier/borrow/MemoryModel/state.h\n(header scaffolding only)"]
    IR["tkc_ir_middleend\n(IRFunction, IRInstruction)"] --> SAIR_CFG
    IR --> SAIR_UAF
```

---

**Related:** [Documentation Index](../index.md) · [IR Index](../intermediate-representation/index.md) · [SAIR Index](sair/index.md) · [Verified Issues](../development/verified-issues.md)
