# Testing

**Language:** English | [Українська](../../uk/development/testing.md)

---

## 1. Introduction

**Location:** `tests/`  
**Framework:** CTest with custom lightweight standalone executables (no GoogleTest/Catch2 dependency).

The three test suites are `lexer_test`, `parser_test` and `source_loader_test`.

## 2. Purpose and Responsibilities

Verify token scanning behavior of `lexer` and recursive `inc` expansion / missing-file error reporting of `SourceLoader`.

## 3. Architecture

| Test name (CTest) | Source file | Target linked | Arguments |
|---|---|---|---|
| `lexer_test` | `tests/test_lexer.cxx` | `tkc_lexer`, `tkc_includes` | *(none)* |
| `parser_test` | `tests/test_parser.cxx` | `tkc_parser`, `tkc_includes` | *(none)* |
| `source_loader_test` | `tests/test_source_loader.cxx` | `tkc_include_sourcre_get`, `tkc_includes` | `${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/source_loader` |

## 4. Internal Implementation

### 4.1 `tests/test_lexer.cxx`

Contains 14 test cases driven by `expectTokens(scanner, name, source, expected)` (which automatically appends `{tokenType::eof, ""}` and verifies both token count and exact `(TokenType, lexeme)` pairs):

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

Returns `EXIT_SUCCESS` if `failed == 0`, else `EXIT_FAILURE`.

### 4.2 `tests/test_source_loader.cxx` and Fixtures

Verifies:
- `parts/two.tk` → `second;`
- `parts/one.tk` → `first; second;` (nested relative `inc`)
- `main.tk` → `start; first; second; middle; second; first; second; end;` (verifies `inc` is **not** deduplicated)
- `missing.tk` → throws `std::runtime_error` mentioning `"absent.tk"`

**Verified test defects:**
1. **Case-sensitive `#include`:** Line 1 of `test_source_loader.cxx` uses `#include "Source/source_loader.hxx"` with capital `S`, while the directory is lowercase `source/` (fails on Linux).
2. **Fixture mismatch in `tests/fixtures/source_loader/main.tk`:**
   ```text
   //start;
   inc "parts/one.tk";
   //middle;
   inc "parts/two.tk";
   inc "parts/one.tk";
   //end;
   ```
   `start;`, `middle;`, and `end;` are commented out with `//` (introduced in commit `a05a935`, `[fix] fix syntax in main.tk`, after PR #17 added the test in `f4fd3b5`), so the lexer skips them completely — directly contradicting `test_source_loader.cxx`, which expects `{"start", "first", "second", "middle", "second", "first", "second", "end"}`!

### 4.3 `tests/test_parser.cxx`

The test passes tokens directly to the parser and checks AST structure, precedence, nested calls and syntax errors. It also checks that `new int value = 42;` declares a variable and `new ptr int(0);` produces an expression. To run it independently of the lexer and source loader, run these commands from the repository root.

```sh
c++ -std=c++20 -Icompiler/tkc_frontend -Icompiler/tkc_frontend/parser \
    compiler/tkc_frontend/parser/src/parser.cxx compiler/tkc_frontend/parser/src/memory.cxx \
    tests/test_parser.cxx -o parser_test
./parser_test
```

### 4.4 Coverage Gaps

The following subsystems currently have **zero** tests in `tests/`:
- `semantic` (`Type`, `symbol`, `smbTable`, `analyzer`)
- `tkc_ir_middleend` (`IRBuilder`, `verifyBlock`/`verifyFunction`/`verifyModule`)
- `safetifier/state` (`MemoryState`, `MemoryStateMerger`)
- `safetifier/sair` (`cfgBuild`, `dataflowAnalysis`, `DataFlowSolver`, `analyzeUAF`)
- `tkc_diagnostics` (`diagnostic_code_gen`)
- `SourceLoader` `use` stdlib resolution, cycle detection, and `MAX_INCLUDE_DEPTH` enforcement
- `file::readFile` extension rejection and read errors

## 5. Public API and Interfaces

Each test executable defines its own `main()` and returns standard process exit codes for CTest.

## 6. Examples and Usage Scenarios

Once build and fixture defects are resolved, tests are run via:

```sh
ctest --test-dir build --output-on-failure
```

*(Note: test execution was not claimed or performed during this documentation-only audit.)*

## 7. Limitations

- **Broken `main.tk` fixture** contradicts `test_source_loader.cxx` expectations.
- **Case-sensitive include** `"Source/source_loader.hxx"` fails on Linux.
- **`mut` keyword untested** in `test_lexer.cxx`.
- **No unit tests** for semantic analyzer, IR, Safetifier, SAIR, or diagnostics.

---

**Related:** [Development Index](index.md) · [Build System](build-system.md) · [Lexer](../frontend/lexer.md) · [SourceLoader](../frontend/source-loader.md) · [Verified Issues](verified-issues.md)
