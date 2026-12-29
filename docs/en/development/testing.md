# Testing

**Language:** English | [Українська](../../uk/development/testing.md)

---

## 1. Introduction

**Location:** `compiler/tkc_frontend/{common,lexer,parser}/tests/`  
**Framework:** CTest with custom lightweight standalone executables (no GoogleTest/Catch2 dependency).

The four test executables live in the frontend subdirectories.

## 2. Purpose and Responsibilities

Verify file, line and column tracking in `SourceLocation`, token scanning of `lexer`, recursive `inc` expansion and missing-file handling of `SourceLoader`, and AST construction / syntax rejection of `parser`.

## 3. Architecture

| Test name (CTest) | Actual source file | Configured link target in CMake | Arguments |
|---|---|---|---|
| `source_location_test` | `compiler/tkc_frontend/common/tests/test_source_location.cxx` | Header only | *(none)* |
| `source_loader_test` | `compiler/tkc_frontend/common/tests/test_source_loader.cxx` *(CMake has stale `common/source/tests/...`)* | `tkc_frontend` | `${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/source_loader` *(stale; actual: `common/tests/fixtures/source_loader`)* |
| `lexer_test` | `compiler/tkc_frontend/lexer/tests/test_lexer.cxx` | `tkc_frontend` | *(none)* |
| `parser_test` | `compiler/tkc_frontend/parser/tests/test_parser.cxx` | `tkc_parser` *(undefined target; should be `tkc_frontend`)* | *(none)* |

## 4. Internal Implementation

### 4.1 `lexer/tests/test_lexer.cxx`

Contains 14 test cases driven by `expectTokens(scanner, name, source, expected)` (automatically appending `{tokenType::eof, ""}` and verifying exact `(TokenType, lexeme)` pairs):

1. `keywords` (20 keywords — **omits `mut`**)
2. `identifiers`
3. `numeric literals`
4. `operators and punctuation` (all 26 operator/punctuation tokens)
5. `string literals` (including `\"` and `\\` escapes)
6. `character literals` (including `\n`, `\'`, `\\`)
7. `whitespace and line comments`
8. `invalid characters` (`@`, `:`, `|`, `.`)
9. `malformed character literals` (`''`, `'ab'`, `'x`)
10. `unterminated string` (`"unfinished`)
11. `empty input`
12. `comment-only input`
13. `lexer reuse: keyword`
14. `lexer reuse: identifier`

**Verified test defect:** `expectTokens()` calls `scanner.mainlexer(source)` with **1 argument**, whereas `lexer::mainlexer` now requires **2 arguments**: `(const std::string& source, std::string source_name)`.

### 4.2 `common/tests/test_source_loader.cxx` and Fixtures

Verifies:
- `parts/two.tk` → `second;`
- `parts/one.tk` → `first; second;` (nested relative `inc`)
- `main.tk` → `start; first; second; middle; second; first; second; end;` (verifies `inc` is **not** deduplicated)
- `missing.tk` → throws `std::runtime_error` mentioning `"absent.tk"`

The `#include "source/source_loader.hxx"` path now matches lowercase `source/`, and `common/tests/fixtures/source_loader/main.tk` now has `start;`, `middle;`, and `end;` uncommented.

### 4.3 `parser/tests/test_parser.cxx`

Supplies tokens directly to `parser(&input).mainparse()` (bypassing `lexer` and `SourceLoader`), verifying:
- Empty program produces zero statements.
- Variable declaration & operator precedence (`int n = 1 + 2 * 3;`).
- Heap allocation declaration (`new int value = 42;`) vs `newExpr` (`new ptr int(0);`).
- Function declaration with parameter, `if`, nested `callExpr`, and `return`.
- Rejection of invalid syntax (`int;`, `fn`, `new ptr`, `1 +`, `{`, `class Box {}`).

### 4.4 Coverage Gaps

The following subsystems currently have **zero** tests:
- `tkc_global_object_register` (`GOR`)
- `semantic` (`Type`, `symbol`, `smbTable`, `analyzer`)
- `tkc_ir_middleend` (`IRBuilder`, `verifyBlock`/`verifyFunction`/`verifyModule`)
- `safetifier/state` (`MemoryState`, `MemoryStateMerger`)
- `safetifier/cfg` (`cfgBuild`, `dataflowAnalysis`, `DataFlowSolver`)
- `safetifier/sair/analyses/uaf` (`analyzeUAF`)
- `tkc_diagnostics` (`diagnostic_code_gen`, `throw_diagnostic`)
- `SourceLoader` `use` stdlib resolution, cycle detection, and `MAX_INCLUDE_DEPTH`
- `file::readFile` extension rejection and read errors

## 5. Public API and Interfaces

Each test executable defines its own `main()` and returns standard process exit codes for CTest.

## 6. Examples and Usage Scenarios

Run the `SourceLocation` test independently of the compiler build.

```sh
cmake -S compiler/tkc_frontend/common/tests -B build/common-tests
cmake --build build/common-tests
ctest --test-dir build/common-tests --output-on-failure
```

Once build and compile defects are resolved, tests are run via:

```sh
ctest --test-dir build --output-on-failure
```

*(Note: test execution was not claimed or performed during this documentation-only audit.)*

## 7. Limitations

- **Stale CMake test paths and link target** in `compiler/tkc_frontend/CMakeLists.txt`.
- **1-arg `mainlexer(source)` call** in `test_lexer.cxx` and `source_loader.cxx`.
- **`mut` keyword untested** in `test_lexer.cxx`.
- **No unit tests** for GOR, semantic analyzer, IR, Safetifier, SAIR, or diagnostics.

---

**Related:** [Development Index](index.md) · [Build System](build-system.md) · [Lexer](../frontend/lexer.md) · [Parser](../frontend/parser.md) · [SourceLoader](../frontend/source-loader.md) · [Verified Issues](verified-issues.md)
