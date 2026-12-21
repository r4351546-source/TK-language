# Types and Memory Model

**Language:** English | [Українська](../../uk/language/types-and-memory-model.md)

---

## 1. Introduction

This page describes TK Language's implemented type forms, pointer and reference rules, explicit heap-allocation syntax, lexical scoping, and program entry-point requirements as enforced by `parser` and `semantic::analyzer`.

## 2. Purpose and Responsibilities

It provides a language-level view linking syntactic constructs in `parser` to their semantic rules in `analyzer`, without duplicating the full internal API tables found in [Semantic Analysis](../semantic/index.md).

## 3. Architecture

### 3.1 Built-in Types

| Source keyword | Token | `typekind` | Can be a variable? | Can be allocated via `new`? |
|---|---|---|---|---|
| `int` | `tokenType::INTEGERTYPE` | `typekind::INTEGER` | Yes | Yes |
| `float` | `tokenType::FLOATTYPE` | `typekind::FLOAT` | Yes | Yes |
| `char` | `tokenType::CHARTYPE` | `typekind::CHAR` | Yes | Yes |
| `bool` | `tokenType::BOOLTYPE` | `typekind::BOOL` | Yes | Yes |
| `void` | `tokenType::VOIDTYPE` | `typekind::VOID` | Only as `ptr void` (not plain `void` or `void&`) | Only as `ptr void` (`pointerDepth > 0`) |
| *(literal only)* | `tokenType::STRING_LITERAL` | `typekind::STRING` | No type keyword exists | No |
| `nullptr` *(literal)* | `tokenType::NULLPTR` | `typekind::NULLPTR` | Compatible with any non-ref `ptr T` | No |

### 3.2 Pointers and References

- **Pointer syntax:** prefix `ptr` repeated `N` times (`ptr int`, `ptr ptr int`). `typeinfo::pointerDepth` counts `ptr` tokens, and `resolvetype()` wraps `Type::pointerTo(...)` `N` times.
- **Reference syntax:** optional trailing `&` (`int&`, `ptr int&`). `typeinfo::isref` is a boolean, so references cannot be chained (`int&&` is not parsed as a reference-to-reference).
- **Dereference:** both prefix `*p` and postfix `p*` produce `UnaryExpr` with `tokenType::MULTIPLY`. Dereferencing `ptr void` is rejected semantically.
- **Address-of:** unary `&expr` requires an lvalue (`VariableExpr`, dereference `UnaryExpr`, or grouped lvalue) and yields `Type::pointerTo(operand.valueType())`.
- **Null compatibility:** `nullptr` is compatible with any pointer type `ptr T` (where `!isRef && pointeeType != nullptr`).

## 4. Internal Implementation

### 4.1 Explicit Heap Allocation and Deallocation

Two allocation syntaxes appear in the parser:

1. **Expression form (`newExpr`):** `new T(initializer)` parsed in `parser::unary()`.
   - Rejects `void` (when `pointerDepth == 0`) and references (`isref == true`).
   - Semantic analyzer checks `tktype::isCompatible(allocatedType, initializerType)` and returns `Type::pointerTo(allocatedType)`.
2. **Declaration form (`varDeclStmt` with `isHeapAllocated = true`):** handled by `parser::heapAllocationDeclaration()`, incrementing `allocatedType.pointerDepth` by 1.
   - Guarded by `isHeapAllocationDeclaration()`, which is **declared and called but undefined** in the repository.

Deallocation uses `delete operand` (`delExpr`):
- `delete nullptr` is explicitly accepted as a no-op returning `typekind::VOID`.
- Any other operand must be a non-reference pointer (`isPtr && !isRef && pointeeType != nullptr`); result type is `typekind::VOID`.

### 4.2 Const Variables

- `const T x = expr;` sets `varDeclStmt::isconst = true` and `symbol::isconst = true`.
- Const variables require an initializer.
- Direct reassignment to a `const` variable (even parenthesized, `(x) = 1`) is rejected in `analyzeExpression` for `assignmentExpr`.
- Constness is **not** part of `Type`; it is tracked only per `symbol`.

### 4.3 Scoping and Entry Point

- Global scope sits at depth `0` in `smbTable`.
- Function bodies, `{ ... }` blocks, and `for` statements push nested scopes via `enterscope()` and pop them via `exitscope()`.
- `main` must exist exactly once at global scope, have return type `int` (not `ptr int` or `int&`), and accept zero parameters.

## 5. Public API and Interfaces

Enforced by `parser::parseType`, `parser::unary`, `parser::heapAllocationDeclaration`, `tktype::isCompatible`, `analyzer::resolvetype`, `analyzer::analyzeVariable`, `analyzer::analyzeExpression`, and `analyzer::entryPoint`.

## 6. Examples and Usage Scenarios

```text
fn int main() {
    const int base = 5;
    int value = base + 1;
    int& alias = value;
    alias = 20;

    ptr int p = new int(alias);
    p* += 10;
    delete p;

    ptr int empty = nullptr;
    delete empty;

    return 0;
}
```

## 7. Limitations

- **No runtime memory semantics:** Without lowering and a backend, `new`/`delete` are only validated statically.
- **No implicit numeric conversions:** `int` and `float` are **not** compatible in assignments, returns, or function calls (`isCompatible` requires exact `kind` equality), although mixed binary arithmetic yields `float` and equality allows numeric comparisons.
- **No `mut` enforcement:** `mut` is tokenized (`tokenType::mut`) but not parsed or semantically enforced.
- **Broken non-lvalue ref check ordering:** See [Statements and Variables](../semantic/statements-and-variables.md) for the lifetime-check placement bug in `analyzeVariable`.
- **No `void` pointer conversion:** `ptr int` and `ptr void` are incompatible under `tktype::isCompatible`.

---

**Related:** [Grammar and Syntax](grammar-and-syntax.md) · [Type System](../semantic/type-system.md) · [Statements and Variables](../semantic/statements-and-variables.md) · [Safetifier Memory State](../safetifier/memory-state.md)
