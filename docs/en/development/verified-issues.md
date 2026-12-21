# Consolidated Verified Issues

**Language:** English | [Українська](../../uk/development/verified-issues.md)

---

## 1. Introduction

This catalog consolidates **every defect verified by direct source inspection** during the documentation audit. Per project instructions, **no source-code files were modified** to fix these issues.

## 2. Build, Link, and Compile Blockers

| ID | Location | Issue |
|---|---|---|
| B-01 | `CMakeLists.txt` | Lists `compiler/tkc_frontend/common/getSource` instead of `common/source`; omits repository root for `include/*.hxx` |
| B-02 | `safetifier/CMakeLists.txt` & `safetifier/sair/CMakeLists.txt` | Duplicate CMake target name `tkc_sftr_sair` |
| B-03 | `safetifier/sair/CMakeLists.txt` | Stale source paths (`analysis/...` instead of `cfg/analysis/...`) and missing `add_subdirectory(analyses)` |
| B-04 | `sair/cfg/analysis/cfg.cpp`, `dataflow.cxx`, `dataflowstate.cxx`, `transferFunctions.cxx`, `solver.cxx` | Stale `#include "safetifier/cfg/analysis/..."` instead of `"safetifier/sair/cfg/analysis/..."` |
| B-05 | `compiler/tkc_frontend/common/sourcepos.hxx` | `inline SourceLocation& spos;` has no initializer; `SourceLocation()` constructor is private |
| B-06 | `compiler/tkc_frontend/parser/parser.hxx` & `src/parser.cxx` | `parser::isHeapAllocationDeclaration() const` is declared and called but never defined |
| B-07 | `safetifier/sair/cfg/engine/cfg.hxx` | Duplicate identical `inline` definitions of `cfg::worklist::push` and `cfg::worklist::empty` |
| B-08 | `compiler/tkc_diagnostics/diagnostics_definitions.hxx` | `diagnostic_info` embeds non-copyable/private-ctor `SourceLocation` by value; `diagnostics::throw_diagnostic` undefined |
| B-09 | `semantic/symbol/symbol.hxx`, `semantic/analyzer/analyzer.hxx`, `tests/test_source_loader.cxx` | Case-sensitive include mismatches (`../Type/type.hxx`, `Type/type.hxx`, `Source/source_loader.hxx`) |
| B-10 | `sair/cfg/engine/cfg.hxx`, `cfg.cpp`, `uaf_methods.h` | Missing explicit standard headers (`<vector>`, `<limits>`) |

## 3. Logic and Correctness Defects

| ID | Location | Issue |
|---|---|---|
| L-01 | `common/source/source_loader.cxx` | `standardLibraryRoot()` on Windows uses unescaped backslashes: `Path("C:\TKlang\tklib\stdlib")` |
| L-02 | `diagnostics/src/diagnostic_code_generator.cxx` | On code collision, calls `generate_code()` recursively without returning its value; header-scope `static std::vector` creates per-TU copies |
| L-03 | `semantic/analyzer/variables.cxx` | Reference lifetime check (`targetLifetime > symbols.currentScopeDepth()`) is placed inside `if (!isLValue(*variable.initializer))` |
| L-04 | `semantic/analyzer/expressions.cxx` | `newExpr` rejects `ptr void` (missing `!allocatedType.isPtr`); non-ref `callExpr` argument check fails to unwrap `argumentType.valueType()` |
| L-05 | `semantic/analyzer/statements.cxx` | `returnstmt` checks `currentReturnType.kind == typekind::VOID` instead of `isVoid(currentReturnType)`, rejecting values returned from `ptr void` functions; `int&` return rejects global non-ref `int` |
| L-06 | `semantic/type/type.cxx` | `tktype::isCompatible(INVALID, INVALID)` returns `true` |
| L-07 | `ir/ir.cxx` | `verifyBlock()` has no `case IRcode::ALLOC:` or `case IRcode::FREE:`, rejecting every block with heap ops; `verifyFunction()` nests `ALLOC`/`FREE` switch inside `if (instruction.opcode == IRcode::RET)` (dead code) |
| L-08 | `safetifier/state/src/pointer.cpp` | `getPointerState()` switch omits `case AllocationState::UNKNOWN:` (so `{LIVE, UNKNOWN}` returns `VALID`); `DANGLING` check runs before `mayBeNull` |
| L-09 | `safetifier/state/src/memory_state_merging.cpp` | `mergeAllocation(UNKNOWN, LIVE)` yields `MAYBE_FREED`; `mergeAllocation(nullopt, nullopt)` leaves `id` uninitialized; one-sided keys preserved verbatim; branch `ALLOC` IDs can collide |
| L-10 | `safetifier/sair/cfg/analysis/dataflow/solver/solver.cxx` | `oldOut` defaults to `MemoryState{}`, skipping `setExitState` on empty output blocks; `ALLOC` inside loops increments `nextAllocationId` monotonically, risking non-termination |
| L-11 | `safetifier/sair/analyses/uaf/uaf.cpp` | `analyzeInstruction` `STORE` has misplaced `{` making valid `STORE` UB; `CALL` has misplaced `{` always returning `SAFE`; `analyzeCall` switch lacks `break`/`continue` in `NULLPTR`/`VALID` cases |
| L-12 | `safetifier/sair/analyses/uaf/uaf_methods.h` & `uaf.cpp` | `getAllocationState(AllocationId id)` actually treats its parameter as a `VariableId` pointer lookup |
| L-13 | `tests/fixtures/source_loader/main.tk` | `//start;`, `//middle;`, `//end;` are commented out, contradicting `tests/test_source_loader.cxx` |

## 4. Unused / Incomplete Scaffolding

- `tokenType::mut` (tokenized, not parsed or checked)
- `VariableExpr::target` (never set or read)
- `analyzer::insideFunction`, `analyzer::loopDepth` (never read)
- `IRBuilder::nextBlockID` (never incremented or read)
- `dataflowAnalysis::transferAllocation`, `transferDeallocation`, `transferAssignment`, `transferPointerAssignment`, `transferReference` (never called by `transferInstruction`)
- `safetifier/borrow/MemoryModel/state.h` (not in CMake, no implementation)
- `FreeInfo`, `UAFDiagnostic`, `analyzeUAF::messtype` (never constructed/used)
- `cmake/compiler_options.cmake` `set_compiler_options()` (never invoked)
- `compiler/tkc_frontend/CMakeLists.txt` (empty target, never added by root CMake)
- `compiler/tkc_diagnostics/` (never called by any subsystem)

## 5. Documentation & Metadata Drift

- `eco.toml` reports `branch = "stabletk"` and `ci = true` (local `.git/HEAD` is `maintk`; no `.github/` directory exists locally).
- `ARCHITECTURE.md` still shows `src/lexer.cxx` only and lists old `docs/` subdirectory names (`docs/ast/`, `docs/ir/`, etc.).
- `docs/examples.md` and `README.md` illustrate planned features (`Limits`, `Temp`, `ODS`, `stat`, `++`) not present in `compiler/`.
- `source_loader.cxx` comment refers to `binaries/ios.tk` while code loads `<stdlib>/<name>.tk`.

---

**Related:** [Development Index](index.md) · [Build System](build-system.md) · [Testing](testing.md) · [Documentation Index](../index.md)
