# TK Language Technical Documentation

**Language:** English | [Українська](../uk/index.md)

---

## 1. Introduction

This is the technical knowledge base for **TK Language** and its compiler infrastructure, **`tkc`**, written for compiler developers and repository contributors.

Every claim in this documentation is verified against the current C++20 source tree, headers, CMake build definitions, and test files in this repository. Where older design notes (`ARCHITECTURE.md`, `README.md`, `docs/examples.md`) diverge from the code, the current implementation is treated as the sole source of truth.

## 2. Repository Map

| Directory / File | Role |
|---|---|
| [`compiler/tkc_frontend/`](frontend/index.md) | Source file I/O, `SourceLocation`, `SourceLoader`, `lexer`, AST, recursive-descent `parser` |
| [`compiler/tkc_static_analysis/semantic/`](semantic/index.md) | Semantic type system, symbol model, scoped `smbTable`, AST `analyzer` |
| [`compiler/tkc_static_analysis/safetifier/`](safetifier/index.md) | Abstract `MemoryState`, `MemoryStateMerger`, `borrow/` scaffolding, and `sair/` (CFG, dataflow, solver, UAF) |
| [`compiler/tkc_ir_middleend/`](intermediate-representation/index.md) | IR data model, `IRBuilder`, `alloc_free.cxx`, structural verifier |
| [`compiler/tkc_diagnostics/`](diagnostics/index.md) | Diagnostic enums (`subsystem`, `level`), `diagnostic_info`, `diagnostic_code_gen` |
| `include/` | Umbrella headers (`lexer.hxx`, `semantic.hxx`, `ir.hxx`, `sair.hxx`) |
| `cmake/` | Shared GCC warning and optimization flags (`compiler_options.cmake`) |
| `tests/` | CTest unit tests (`test_lexer.cxx`, `test_source_loader.cxx`) and fixtures |
| `CMakeLists.txt` | Root CMake 3.20 / C++20 project configuration and `tkc_includes` interface target |
| `eco.toml` | Project metadata and self-reported component/feature flags |

## 3. Verified Implementation Status

> **Important:** The repository contains modular static-library foundations and component implementations. It does **not** currently contain a compiler driver/executable, an AST-to-IR lowering pass, a code-generation backend, a complete leak-analysis pass, or a wired end-to-end compilation pipeline.

| Subsystem / Component | Verified Status | Notes |
|---|---|---|
| Frontend — Common (`file`, `sourcepos.hxx`) | Implemented (with defect) | `inline SourceLocation& spos;` is an uninitialized reference declaration |
| Frontend — `SourceLoader` | Implemented (with defect) | `inc`/`use` expansion; unescaped Windows path literal in `standardLibraryRoot()` |
| Frontend — `lexer` | Implemented | Scans keywords, identifiers, numbers, strings, chars, operators, `//` comments; `mut` is tokenized but not parsed |
| Frontend — AST (`exprs.hxx`, `stmts.hxx`) | Implemented | `Expr` and `stmt` hierarchies with `std::unique_ptr` ownership |
| Frontend — `parser` | Implemented (with defect) | `isHeapAllocationDeclaration()` is declared and called but has no definition |
| Semantic — Type system (`type.hxx`, `type.cxx`) | Implemented | Recursive `Type` with `isPtr`, `isRef`, `pointeeType`, and `tktype::isCompatible` |
| Semantic — Symbols & scopes (`symbol.*`, `smb.*`) | Implemented | Stack of hash maps; tracks `scopeDepth` and `referentScopeDepth` |
| Semantic — `analyzer` | Implemented (with defects) | Validates decls, exprs, stmts, `main`, return paths; subtle bugs in `analyzeVariable` reference branch |
| IR — Data model (`ir.hxx`) | Implemented | `IRModule`, `IRFunction`, `BasicBlock`, `IRInstruction`, `IRValue`, `IRType`, `IRConst` |
| IR — `IRBuilder` (`ir.cxx`, `alloc_free.cxx`) | Implemented (with defects) | `verifyBlock` rejects `ALLOC`/`FREE`; dead `ALLOC`/`FREE` switch inside `if (RET)` in `verifyFunction` |
| Safetifier — `MemoryState` (`state/`) | Implemented | Monotonic `AllocationId`, allocation/pointer maps, `freeAllocation`, `getPointerState` |
| Safetifier — `MemoryStateMerger` | Implemented | Join over allocations and pointers, `std::optional` overloads |
| Safetifier — Borrow (`borrow/MemoryModel/state.h`) | Header scaffolding only | Defines `BorrowKind`, `BorrowInfo`, `borrowState`, `state`; not in CMake |
| Safetifier — SAIR CFG (`sair/cfg/`) | Implemented (with build defects) | `sair/CMakeLists.txt` stale paths; wrong `#include`; duplicate `worklist` inline definitions |
| Safetifier — SAIR Dataflow & Solver | Implemented (with build defects) | BFS reachability, RPO, `transfer*` functions, worklist fixed-point `DataFlowSolver` |
| Safetifier — SAIR UAF (`sair/analyses/uaf/`) | Partial (with defects) | Brace/fallthrough bugs in `STORE`, `CALL`, and `analyzeCall`; no leak analyzer |
| Diagnostics (`tkc_diagnostics/`) | Initial foundation | Enums, structs, `generate_code()` (missing `return` on collision); `throw_diagnostic` undefined |
| Limits, Temp, ODS | Planned only | Described in `README.md` and `docs/examples.md`; no implementation in `compiler/` |
| Backend / Code generation | Planned only | Not present in repository |

## 4. Navigation

### Subsystems

- [Architecture](architecture/index.md) — High-level vs actual architecture, module boundaries, data flow, repository evolution
- [Language Reference](language/index.md) — Verified EBNF grammar, implemented syntax, types, memory model, and contrast with planned features
- [Frontend](frontend/index.md) — File I/O, `SourceLocation`, `SourceLoader`, `lexer`, AST, and `parser`
- [Semantic Analysis](semantic/index.md) — Type system, symbol table, scopes, `analyzer`, expressions, statements, and variables
- [Intermediate Representation](intermediate-representation/index.md) — IR data model, `IRBuilder`, and IR verification
- [Safetifier and SAIR](safetifier/index.md) — Reusable memory model, state merging, borrow scaffolding, CFG engine, dataflow solver, and UAF analysis
- [Diagnostics](diagnostics/index.md) — Diagnostic taxonomy and code generator
- [Development, Build, and Tests](development/index.md) — CMake targets, compiler options, CTest suite, and consolidated verified issues

### Reference

- [Bilingual Glossary (EN ↔ UK)](glossary.md)
- [Consolidated Verified Issues](development/verified-issues.md)
- [Conceptual Language Examples (`docs/examples.md`)](../examples.md) *(note: includes planned concepts)*

## 5. Verification Methodology

All documentation pages were cross-checked directly against the repository's `.hxx`, `.h`, `.cxx`, `.cpp`, `CMakeLists.txt`, and test files. Build and test execution results are **not** asserted unless directly observed; instead, compile-time and logic defects visible in source inspection are explicitly documented with file and symbol references.

---

**Related:** [Architecture](architecture/index.md) · [Glossary](glossary.md) · [Українська версія](../uk/index.md)
