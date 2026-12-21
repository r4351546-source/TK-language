# Repository Evolution

**Language:** English | [Українська](../../uk/architecture/repository-evolution.md)

---

## 1. Introduction

This page summarizes verified architectural history observed via read-only `git log` inspection (last 40 commits on branch `maintk`) and explains why several stale paths and comments exist in the current tree.

## 2. Purpose and Responsibilities

Contributors frequently encounter mismatched `#include` paths, outdated comments, or stale CMake entries. Understanding recent refactoring commits clarifies which names are current and which are historical leftovers.

## 3. Architecture

Current branch reference in `.git/HEAD`: `maintk`.

> **Note:** `eco.toml` lists `[development] branch = "stabletk"`, whereas the checked-out local branch in `.git/HEAD` is `maintk`.

## 4. Internal Implementation

### 4.1 Key Verified Commits (from `git log --oneline -n 40`)

| Commit hash (prefix) | Summary | Architectural impact |
|---|---|---|
| `3a81143` | `[safetifier/borrow] fix old realization and dublication of sources about memory state` | Deduplicated memory-state definitions between `borrow/` and `state/` |
| `b5103dc` | `[safetifier] implement borrow state start archtecture [lexer] ... add new token "mut"` | Added `borrow/MemoryModel/state.h` and `tokenType::mut` (unimplemented in AST/parser) |
| `6f6d5fe`–`c4bbca5` | UAF analyzer incremental commits (`uaf.cpp`, `analyzeReturn`, etc.) | Built out `safetifier/sair/analyses/uaf/` |
| `4e1e42f` | `[safetifier] im start make metod ... analyzeCall ... realization not full ... [source position] add global source position` | Confirms `analyzeCall()` is intentionally incomplete WIP; introduced global `spos` |
| `f92d895` | `[source location] add mechanisms to find out source position and not big refactor` | Wired `spos` into `file`/`lexer` |
| `97dfc77` | `[refactor] make new CMakeLists.txt for new paths and make new names for directories` | Intermediate CMake and directory rename pass |
| `14f8ffb`–`21eedf2` | `eco.toml` added and license switched from custom TKIPL to Apache-2.0 (`173751d`) | Established project metadata and licensing |
| `5826fc5`–`abdfa53` | Modular CMakeLists rollout | Introduced per-module static library targets |
| `f4fd3b5` / `1e34445` | PR #17: `[tests] cover SourceLoader include expansion` | Added `test_source_loader.cxx` and fixtures |
| `a05a935` | `[fix] fix syntax in main.tk` | Commented out `start;`, `middle;`, `end;` in `tests/fixtures/source_loader/main.tk`, breaking test expectations |
| `d44112c` | `[docs] implement new ARCHITECTURE.md ... [source loader] make new paths for 'use' declaration` | Updated `SourceLoader::standardLibraryRoot()` |
| `170b585` | `[semantic] split analyzer functions analyzeVariable, analyzeExpression, analyzeStatement into separate files` | Created `variables.cxx`, `expressions.cxx`, `statements.cxx` |
| `91bc6a5` | `[diagnostics] implemented body for diagnostics engine` | Added `diagnostic_code_generator.cxx` |
| `aad25c2` | `[cmake] implement CMakeLists.txt for diagnostics and remade old ... generate_code()` | Added `compiler/tkc_diagnostics/CMakeLists.txt` and rewrote `generate_code()` |
| `27caa17` | `[refactor] refactor structure of directories and files` | Reorganized compiler into `tkc_frontend`, `tkc_ir_middleend`, `tkc_static_analysis`, `tkc_diagnostics`; moved `sair` under `safetifier/` |
| `e5b2620` | `[docs] update ARCHITECTURE.md` | Current `HEAD` commit |

*(Read-only inspection only; no Git state-changing commands were executed.)*

### 4.2 Leftovers Explained by the Directory Refactor (`27caa173`)

The directory restructuring accounts for several path mismatches verified in the current code:

- `CMakeLists.txt` still lists `compiler/tkc_frontend/common/getSource` (actual directory: `compiler/tkc_frontend/common/source`).
- `compiler/tkc_static_analysis/safetifier/sair/CMakeLists.txt` still lists `analysis/cfg.cpp` and `analysis/dataflow/...` (actual prefix: `cfg/analysis/...`).
- `cfg.cpp`, `dataflow.cxx`, `dataflowstate.cxx`, `transferFunctions.cxx`, and `solver.cxx` still include `"safetifier/cfg/analysis/..."` instead of `"safetifier/sair/cfg/analysis/..."`.
- `compiler/tkc_frontend/ast/exprs.hxx` header comment still says `compiler/parser/ast.hxx`.
- `include/sair.hxx` reflects the **new** paths under `compiler/tkc_static_analysis/safetifier/sair/`.
- `lexer.cxx` was split into `lexer.cxx`, `read_identifiers.cxx`, and `read_operators.cxx`, although `ARCHITECTURE.md` still shows only `src/lexer.cxx`.

## 5. Public API and Interfaces

Not applicable; this page records historical repository layout rather than an API surface.

## 6. Examples and Usage Scenarios

When reading `#include` directives in `compiler/`, compare them against actual filesystem paths documented in each subsystem page and the [Consolidated Verified Issues](../development/verified-issues.md) list.

## 7. Limitations

Only the most recent 40 commits on `maintk` were surveyed; earlier repository commits and remote branches were not inspected.

---

**Related:** [Architectural Overview](overview.md) · [Build System](../development/build-system.md) · [Verified Issues](../development/verified-issues.md)
