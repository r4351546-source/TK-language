# Architectural Overview

**Language:** English | [Українська](../../uk/architecture/overview.md)

---

## 1. Introduction

`tkc` is structured as a modular C++20 compiler library tree divided into four top-level directories under `compiler/`:

- `compiler/tkc_frontend/` — source acquisition, tokenization, AST definitions, recursive-descent parsing.
- `compiler/tkc_static_analysis/` — AST-level semantic analysis (`semantic/`) and static memory-safety infrastructure (`safetifier/`, which currently also contains `sair/` and `borrow/`).
- `compiler/tkc_ir_middleend/` — representation-independent intermediate representation (`ir/`).
- `compiler/tkc_diagnostics/` — shared diagnostic metadata and random diagnostic code generation.

## 2. Purpose and Responsibilities

The architecture aims to enforce clear representation boundaries:

1. **Source text → Tokens:** handled by `file`, `SourceLoader`, and `lexer`.
2. **Tokens → AST:** handled by `parser` producing `program`, `stmt`, and `Expr` nodes.
3. **AST validation:** handled by `semantic` (`analyzer`, `Type`, `symbol`, `smbTable`).
4. **IR representation:** handled by `tkc_ir_middleend` (`IRModule`, `IRFunction`, `BasicBlock`, `IRInstruction`, `IRBuilder`).
5. **Memory-safety analysis:** handled by `safetifier/state` (reusable abstract memory model) and `safetifier/sair` (IR-oriented CFG, dataflow solver, and UAF checks).
6. **Diagnostics:** scaffolded in `tkc_diagnostics`.

## 3. Architecture

### 3.1 Verified Implemented Component Graph

Solid arrows represent verified `#include` or type-level dependencies in the current source tree. Dashed arrows represent **absent** pipeline stages that are **not** implemented.

```mermaid
flowchart TD
    FILE["common/file (file)"] --> SL["common/source (SourceLoader)"]
    SPOS["common/sourcepos.hxx (SourceLocation / spos)"] --> FILE
    SPOS --> LEX["lexer (lexer, token, tokenType)"]
    SPOS --> DIAG["tkc_diagnostics"]
    LEX --> SL
    LEX --> AST["ast (Expr, stmt, typeinfo, program)"]
    LEX --> PARSER["parser (parser)"]
    AST --> PARSER
    AST --> SEM["semantic (analyzer, Type, symbol, smbTable)"]
    IR["tkc_ir_middleend (IRModule, IRFunction, IRBuilder)"] --> SAIR_CFG["safetifier/sair/cfg"]
    STATE["safetifier/state (MemoryState, MemoryStateMerger)"] --> SAIR_CFG
    STATE --> BORROW["safetifier/borrow/MemoryModel/state.h (header only)"]
    IR --> SAIR_UAF["safetifier/sair/analyses/uaf (analyzeUAF)"]
    STATE --> SAIR_UAF
    SAIR_CFG --> SAIR_UAF

    SEM -. "NOT IMPLEMENTED: AST→IR lowering" .-> IR
    SAIR_UAF -. "NOT IMPLEMENTED: backend / codegen" .-> BACKEND["Target Backend (planned)"]
```

### 3.2 Separation Between Safetifier and SAIR

In the conceptual TK Language architecture:

- **Safetifier** is the reusable memory-safety analysis library (providing abstract memory state, state merging, and future borrow checks).
- **SAIR** (*Semantic Analysis for Intermediate Representation*) is the IR-specific consumer that builds a CFG from `IRFunction`, runs dataflow propagation over `MemoryState`, and checks IR instructions for memory correctness.

In the **actual repository layout**, SAIR lives inside `compiler/tkc_static_analysis/safetifier/sair/` rather than under `compiler/tkc_ir_middleend/`. Its code directly consumes `IRFunction`/`IRInstruction` from `ir/ir.hxx` and `MemoryState`/`MemoryStateMerger` from `safetifier/state/`.

## 4. Internal Implementation

### 4.1 Representation Independence

TK Language maintains **three distinct type representations** with no automatic coupling:

| Layer | Type representation | Location |
|---|---|---|
| AST (syntactic) | `struct typeinfo { token baseType; unsigned pointerDepth; bool isref; }` | `compiler/tkc_frontend/ast/exprs.hxx` |
| Semantic | `struct Type { typekind kind; bool isPtr; bool isRef; std::shared_ptr<Type> pointeeType; }` | `compiler/tkc_static_analysis/semantic/type/type.hxx` |
| IR | `enum class IRType { VOID, I8, I16, I32, I64, F32, F64, PTR }` | `compiler/tkc_ir_middleend/ir/ir.hxx` |

Conversion from `typeinfo` to `Type` is implemented by `analyzer::resolvetype()`. Conversion from `Type` to `IRType` is **not** implemented because AST-to-IR lowering does not exist yet.

### 4.2 Ownership Model Across Subsystems

| Component | Ownership pattern | Risk / Invariant |
|---|---|---|
| AST (`Expr`, `stmt`, `program`) | Exclusive ownership via `std::unique_ptr` (`ExprPtr`, `stmtptr`) | Safe tree destruction; no shared mutable cycles |
| `parser` | Non-owning `std::vector<token>* tokens` | Caller must keep token vector alive during `mainparse()` |
| `Type` | Shared ownership via `std::shared_ptr<Type> pointeeType` | Immutable-by-value usage; recursive equality and stringification |
| `IRBuilder` | Non-owning `IRModule* module` | Caller must keep `IRModule` alive and avoid dangling pointers |
| `cfg::control_flow_graph` | Non-owning `const IRFunction* function` | `function` and its `blocks` must outlive the CFG and must not be reallocated |
| `analyzeUAF` | Non-owning mutable reference `MemoryState& memory` | Caller must keep `MemoryState` alive; some methods ignore `this->memory` and take an explicit `const MemoryState&` parameter |
| `SourceLocation` | Global reference `inline SourceLocation& spos;` | **Defect:** declared as an uninitialized reference; private constructor prevents instantiation |

## 5. Public API and Interfaces

Top-level umbrella headers under `include/` expose four subsystems:

- `include/lexer.hxx` → `lexer.hxx`, `tokens.hxx`
- `include/semantic.hxx` → `analyzer.hxx`, `type.hxx`, `smbtable.hxx`, `symbol.hxx`
- `include/ir.hxx` → `ir.hxx`, `ir_methods.hxx`
- `include/sair.hxx` → `cfg/engine/cfg.hxx`, `cfg/engine/edge.hxx`, `cfg/analysis/cfg.h`, `cfg/analysis/dataflow/solver/solver.hxx`, `analyses/uaf/uaf_methods.h`, `analyses/uaf/uaf_state.h`

There are no umbrella headers for `parser`, `ast`, `source_loader`, `safetifier/state`, or `diagnostics`.

## 6. Examples and Usage Scenarios

Because there is no `main()` compiler driver executable in the repository, subsystems are currently invoked directly as libraries (as shown in `tests/test_lexer.cxx` and `tests/test_source_loader.cxx`). See [Data Flow and Pipeline](data-flow-and-pipeline.md) for the exact programmatic hand-off between stages.

## 7. Limitations

- **No compiler driver:** There is no CLI binary (`tkc`) connecting the stages.
- **No AST→IR lowering:** `tkc_frontend` / `semantic` and `tkc_ir_middleend` are completely disconnected.
- **No diagnostics integration:** Frontend, semantic analyzer, IR builder, and SAIR report errors via `std::cerr` or C++ exceptions rather than `tkc_diagnostics`.
- **No backend:** Target code generation (x86_64, ARM64) does not exist.
- **Build-system drift:** `CMakeLists.txt` and `sair/CMakeLists.txt` contain stale include/source paths from refactoring; see [Build System](../development/build-system.md).

---

**Related:** [Architecture Index](index.md) · [Data Flow and Pipeline](data-flow-and-pipeline.md) · [Repository Evolution](repository-evolution.md) · [Verified Issues](../development/verified-issues.md)
