# Development, Build, and Tests

**Language:** English | [Українська](../../uk/development/index.md)

---

## 1. Purpose

This section documents the CMake 3.20 / C++20 build configuration, GCC compiler options, `eco.toml` metadata, CTest suite, fixtures, and a consolidated index of every verified compile, link, CMake, and logic defect found during this documentation audit.

## 2. Documents in This Section

| Document | Scope |
|---|---|
| [Build System](build-system.md) | Root `CMakeLists.txt`, `cmake/compiler_options.cmake`, all CMake targets, `tkc_includes`, `eco.toml`, build defects |
| [Testing](testing.md) | `tests/test_lexer.cxx`, `tests/test_source_loader.cxx`, fixtures, coverage gaps |
| [Verified Issues](verified-issues.md) | Consolidated read-only audit catalog of verified defects across the entire codebase |

---

**Related:** [Documentation Index](../index.md) · [Repository Evolution](../architecture/repository-evolution.md) · [`CONTRIBUTING.md`](../../../CONTRIBUTING.md)
