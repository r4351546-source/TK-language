# Architecture

**Language:** English | [Українська](../../uk/architecture/index.md)

---

## 1. Purpose

This section documents the architectural organization of `tkc` as implemented in the repository, separating verified component relationships from the intended end-to-end compiler pipeline described in `ARCHITECTURE.md`.

## 2. Documents in This Section

| Document | Scope |
|---|---|
| [Architectural Overview](overview.md) | Intended vs implemented layers, component boundaries, dependency graph, key architectural invariants |
| [Data Flow and Pipeline](data-flow-and-pipeline.md) | Exact data types passed between stages, umbrella headers in `include/`, missing integration glue |
| [Repository Evolution](repository-evolution.md) | Structural evolution recorded in Git history (`maintk` branch) and current filesystem layout |

## 3. Quick Dependency Summary

- `tkc_frontend/common/source` depends on `tkc_frontend/lexer` and `tkc_frontend/common/file`.
- `tkc_frontend/parser` consumes `std::vector<token>` from `lexer`/`SourceLoader` and emits `program` (`ast/`).
- `tkc_static_analysis/semantic` consumes `program` (`ast/`).
- `tkc_ir_middleend` is standalone (no dependency on AST or semantic types).
- `tkc_static_analysis/safetifier/sair` consumes `IRFunction` and `IRInstruction` from `tkc_ir_middleend` and `MemoryState` / `MemoryStateMerger` from `safetifier/state`.
- `tkc_diagnostics` depends on `SourceLocation` (`compiler/tkc_frontend/common/sourcepos.hxx`).

---

**Related:** [Documentation Index](../index.md) · [Frontend](../frontend/index.md) · [Semantic Analysis](../semantic/index.md) · [Intermediate Representation](../intermediate-representation/index.md) · [Safetifier and SAIR](../safetifier/index.md) · [Build System](../development/build-system.md)
