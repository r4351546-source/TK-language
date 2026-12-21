# Build System

**Language:** English | [Українська](../../uk/development/build-system.md)

---

## 1. Introduction

**Location:** `CMakeLists.txt`, `cmake/compiler_options.cmake`, component `CMakeLists.txt` files, and `eco.toml`

TK Language uses **CMake >= 3.20** with **C++20** (`CMAKE_CXX_STANDARD_REQUIRED ON`, `CMAKE_CXX_EXTENSIONS OFF`) and explicitly hardcodes `set(CMAKE_CXX_COMPILER "g++")`.

## 2. Purpose and Responsibilities

Coordinate modular static-library targets across compiler subsystems, share include directories via the `tkc_includes` `INTERFACE` library, and register CTest unit tests when `BUILD_TESTING` is enabled.

## 3. Architecture

### 3.1 CMake Target Map

| Target | Type | `CMakeLists.txt` | Sources | Links |
|---|---|---|---|---|
| `tkc_includes` | `INTERFACE` | Root `CMakeLists.txt` | *(include dirs only)* | — |
| `tkc_lexer` | `STATIC` | `compiler/tkc_frontend/lexer/CMakeLists.txt` | `src/lexer.cxx`, `src/read_identifiers.cxx`, `src/read_operators.cxx` | `tkc_includes`, `tkc_file_source` |
| `tkc_parser` | `STATIC` | `compiler/tkc_frontend/parser/CMakeLists.txt` | `src/memory.cxx`, `src/parser.cxx` | `tkc_includes` |
| `tkc_file_source` | `STATIC` | `compiler/tkc_frontend/common/CMakeLists.txt` | `file/file.cxx` | `tkc_includes` |
| `tkc_include_sourcre_get` | `STATIC` | `compiler/tkc_frontend/common/CMakeLists.txt` | `source/source_loader.cxx` | `tkc_includes`, `tkc_lexer`, `tkc_file_source` |
| `tkc_ir` | `STATIC` | `compiler/tkc_ir_middleend/CMakeLists.txt` | `ir/ir.cxx`, `ir/alloc_free.cxx` | `tkc_includes` |
| `tkc_semantic` | `STATIC` | `compiler/tkc_static_analysis/semantic/CMakeLists.txt` | `analyzer/{analyzer,statements,expressions,variables}.cxx`, `type/type.cxx`, `symbol/symbol.cxx`, `symboltable/smb.cxx` | `tkc_includes` |
| `tkc_sftr_sair` | `STATIC` | `safetifier/CMakeLists.txt` **AND** `safetifier/sair/CMakeLists.txt` *(duplicate name!)* | See §4.1 | `tkc_includes` |
| `tkc_sftr_state` | `STATIC` | `safetifier/state/CMakeLists.txt` | `src/allocation.cxx`, `src/memory_state_merging.cpp`, `src/pointer.cpp` | `tkc_includes` |
| `tkc_sftr_uaf_analysis` | `STATIC` | `safetifier/sair/analyses/CMakeLists.txt` *(not added by parent!)* | `uaf/uaf.cpp` | `tkc_includes` |
| `tkc_diagnostic` | `STATIC` | `compiler/tkc_diagnostics/CMakeLists.txt` | `src/diagnostic_code_generator.cxx` | `tkc_includes` |
| `lexer_test` | `EXECUTABLE` | Root `CMakeLists.txt` (under `BUILD_TESTING`) | `tests/test_lexer.cxx` | `tkc_lexer`, `tkc_includes` |
| `source_loader_test` | `EXECUTABLE` | Root `CMakeLists.txt` (under `BUILD_TESTING`) | `tests/test_source_loader.cxx` | `tkc_include_sourcre_get`, `tkc_includes` |

*(Note: `compiler/tkc_frontend/CMakeLists.txt` defines an empty `tkc_frontend` static library, but root `CMakeLists.txt` never calls `add_subdirectory(compiler/tkc_frontend)`.)*

## 4. Internal Implementation

### 4.1 Verified CMake Defects

1. **Duplicate target name `tkc_sftr_sair`:** Defined in **both** `compiler/tkc_static_analysis/safetifier/CMakeLists.txt` (with no sources) and `compiler/tkc_static_analysis/safetifier/sair/CMakeLists.txt`. CMake rejects duplicate target names at configure time.
2. **Stale source paths in `sair/CMakeLists.txt`:** Lists `analysis/cfg.cpp`, `analysis/dataflow/...` instead of `cfg/analysis/cfg.cpp`, `cfg/analysis/dataflow/...`.
3. **Missing `add_subdirectory(analyses)`** in `sair/CMakeLists.txt`: `tkc_sftr_uaf_analysis` is never built.
4. **Stale include directory in root `CMakeLists.txt`:** `tkc_includes` lists `${CMAKE_CURRENT_SOURCE_DIR}/compiler/tkc_frontend/common/getSource` instead of `common/source`.
5. **Missing repository-root include directory:** `tkc_includes` does not add `${CMAKE_CURRENT_SOURCE_DIR}`, which `include/*.hxx` umbrella headers expect.
6. **Target-linking order:** Root `CMakeLists.txt` calls `target_link_libraries(tkc_file_source ...)` *before* `tkc_includes` is used as a full dependency graph — works only after `add_library(tkc_includes INTERFACE)` (which it does), though `tkc_file_source` already links `tkc_includes` in its own `CMakeLists.txt`.
7. **Target name typos:** `tkc_include_sourcre_get` (`sourcre`) and `tkc_diagnostic` (singular vs `tkc_diagnostics/`).

### 4.2 Compiler Options (`cmake/compiler_options.cmake`)

Defines `set_compiler_options(TARGET_NAME)`:
- For GNU (`CMAKE_CXX_COMPILER_ID MATCHES "GNU"`): `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`.
- Per-config: `-O0` for `Debug`, `-O3` for `Release`.
- **Note:** This helper function is **never called** on any target in the repository!

### 4.3 `eco.toml` Metadata vs Actual Code

| Field in `eco.toml` | Value | Verified reality |
|---|---|---|
| `[compiler.components] safetifier` | `true` | Partial foundations; build & logic defects |
| `[compiler.components] codegen` | `false` | Confirmed absent |
| `[features] limits`, `temp`, `ods`, `type_inference` | `"planned"` | Confirmed absent |
| `[development] branch` | `"stabletk"` | Local `.git/HEAD` is `maintk` |
| `[development] ci` | `true` | No `.github/` workflow files exist in this local repository tree |

## 5. Public API and Interfaces

Not a C++ API; CMake targets and `set_compiler_options(TARGET_NAME)` constitute the build interface.

## 6. Examples and Usage Scenarios

Standard CMake configure/build/test commands (note: currently blocked by the verified CMake and compile defects listed in [Verified Issues](verified-issues.md)):

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## 7. Limitations

- **Unconfigurable / unbuildable as-is** due to duplicate `tkc_sftr_sair` target, stale `sair/CMakeLists.txt` paths, `spos`, `isHeapAllocationDeclaration`, duplicate `worklist` methods, and stale `#include` paths.
- **`set_compiler_options()` unused.**
- **Hardcoded `g++`** overrides user-selected `CXX` / toolchain files.
- **No executable `tkc` target** or install rules.

---

**Related:** [Development Index](index.md) · [Testing](testing.md) · [Verified Issues](verified-issues.md) · [Repository Evolution](../architecture/repository-evolution.md)
