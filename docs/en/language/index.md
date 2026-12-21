# Language Reference

**Language:** English | [Українська](../../uk/language/index.md)

---

## 1. Purpose

This section documents the **implemented** TK Language syntax, grammar, type rules, and memory-management constructs as recognized by `lexer`, `SourceLoader`, `parser`, and `semantic::analyzer`.

> **Important:** Conceptual features described in `README.md` and `docs/examples.md` — such as **Limits** (`limits`, `#heap`, `#stack`, `#recursion`, `#thread`), **Temp** (`phase`, `#init`, `#error_get`, `#end`), **ODS** (`objs`, `#One objs`), `stat`, and postfix `++` — are **not** tokenized, parsed, or analyzed by the current compiler and are therefore excluded from the implemented language specification.

## 2. Documents in This Section

| Document | Scope |
|---|---|
| [Grammar and Syntax](grammar-and-syntax.md) | Formal EBNF grammar derived directly from `lexer` and `parser`, plus operator precedence table |
| [Types and Memory Model](types-and-memory-model.md) | Built-in types, `ptr`/`&` syntax, `new`/`delete`, `const`, scoping, and `main` entry point rules |

---

**Related:** [Documentation Index](../index.md) · [Frontend](../frontend/index.md) · [Semantic Analysis](../semantic/index.md) · [Conceptual Examples (`docs/examples.md`)](../../examples.md)
