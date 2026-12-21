# Semantic Analysis (`compiler/tkc_static_analysis/semantic/`)

**Language:** English | [Українська](../../uk/semantic/index.md)

---

## 1. Purpose

Frontend semantic analysis validates AST programs (`program`) produced by `parser`, checking declarations, types, scopes, lvalues, reference lifetimes (scope-depth tracking), `const` mutability, function signatures, return paths, and the `main` entry point.

It is distinct from **SAIR**, which operates on IR (`IRFunction`) inside `safetifier/sair/`.

## 2. Documents in This Section

| Document | Primary files |
|---|---|
| [Type System](type-system.md) | `type/type.hxx`, `type/type.cxx` |
| [Symbols and Scopes](symbols-and-scopes.md) | `symbol/symbol.hxx`, `symbol/symbol.cxx`, `symboltable/smbtable.hxx`, `symboltable/smb.cxx` |
| [Semantic Analyzer](analyzer.md) | `analyzer/analyzer.hxx`, `analyzer/analyzer.cxx` |
| [Expression Analysis](expressions.md) | `analyzer/expressions.cxx` |
| [Statements and Variables](statements-and-variables.md) | `analyzer/statements.cxx`, `analyzer/variables.cxx` |

**CMake target:** `tkc_semantic`  
**Umbrella header:** `include/semantic.hxx`

---

**Related:** [Documentation Index](../index.md) · [Frontend](../frontend/index.md) · [Language Reference](../language/index.md) · [SAIR Index](../safetifier/sair/index.md)
