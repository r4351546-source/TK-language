# Expression Analysis

**Language:** English | [Українська](../../uk/semantic/expressions.md)

---

## 1. Introduction

**Location:** `compiler/tkc_static_analysis/semantic/analyzer/expressions.cxx`  
**Method:** `Type analyzer::analyzeExpression(const Expr& expression)`

Dispatches across all 9 `Expr` subclasses via `dynamic_cast`, returning `Type{typekind::INVALID}` on error after calling `reportError()`.

## 2. Purpose and Responsibilities

Type-check literals, identifier lookups, groupings, `new`/`delete`, unary operators (`-`, `+`, `!`, `&`, `*`), binary operators, assignments (including `const` checks), and function calls (arity, argument types, and lvalue requirement for reference parameters).

## 3. Architecture

All branches return a resolved `Type`. Errors short-circuit to `invalid` (`Type{typekind::INVALID}`), suppressing cascading errors when operands already returned `INVALID`.

## 4. Internal Implementation

### 4.1 Expression Rules Matrix

| AST node | Accepted operands / preconditions | Result type |
|---|---|---|
| `LiteralExpr` | `STRING_LITERAL`, `INTEGER_LITERAL`, `FLOAT_LITERAL`, `CHAR_LITERAL`, `NULLPTR`, `TRUE`, `FALSE` | `STRING`, `INTEGER`, `FLOAT`, `CHAR`, `NULLPTR`, `BOOL` |
| `VariableExpr` | Must exist in `symbols.lookup(name)` and not have `kind == FUNCTION` | `found->type` (may be a reference `T&`) |
| `groupingExpr` | `expression != nullptr` | `analyzeExpression(*expression)` |
| `newExpr` | Non-null `initializer`; `allocatedType` not `INVALID`, not `VOID`, not `isRef`; `isCompatible(allocatedType, initializerType)` | `Type::pointerTo(allocatedType)` |
| `delExpr` | Non-null `operand`; either `NULLPTR` (non-ptr) or `isPtr && !isRef && pointeeType != nullptr` | `Type{VOID}` |
| `UnaryExpr` (`+`, `-`) | `isNumeric(operand)` | `operand.valueType()` |
| `UnaryExpr` (`!`) | `isBool(operand)` | `Type{BOOL}` |
| `UnaryExpr` (`&`) | `isLValue(*unary->right)` | `Type::pointerTo(operand.valueType())` |
| `UnaryExpr` (`*`) | `pointerType = operand.valueType()`; must be `isPtr && pointeeType != nullptr`; pointee must not be plain `VOID` | `pointee.valueType()` |
| `BinaryExpr` (`+`, `-`, `*`, `/`) | Both `isNumeric` | `FLOAT` if either `left.kind == FLOAT \|\| right.kind == FLOAT`, else `INTEGER` |
| `BinaryExpr` (`==`, `!=`) | `isCompatible(left, right)` OR both `isNumeric` | `Type{BOOL}` |
| `BinaryExpr` (`<`, `>`, `<=`, `>=`) | Both `isNumeric` | `Type{BOOL}` |
| `BinaryExpr` (`&&`, `\|\|`) | Both `isBool` | `Type{BOOL}` |
| `assignmentExpr` (`=`) | Unwraps `groupingExpr` on target to check `const` & non-`FUNCTION`; `isCompatible(targetType, valueType)` (both unwrapped via `valueType()`) | `targetType` |
| `assignmentExpr` (`+=`, `-=`, `*=`, `/=`) | Both `isNumeric`; `resultType = (either FLOAT) ? FLOAT : INTEGER`; checks `isCompatible(targetType, resultType)` | `targetType` |
| `callExpr` | `callee` must be `VariableExpr` naming a `FUNCTION`; arity matches; per-arg check (see §4.2) | `function->type` |

### 4.2 Subtle Details and Edge Cases

1. **`newExpr` rejects `ptr void`:** Unlike `parser::unary()` (which allows `new ptr void(...)` because `pointerDepth > 0`), `expressions.cxx` checks `allocatedType.kind == typekind::VOID` *without* checking `!allocatedType.isPtr`! Because `Type::pointerTo(VOID)` keeps `kind == VOID`, `new ptr void(...)` is rejected semantically.
2. **Mixed arithmetic with reference operand:** For `+`/`-`/`*`/`/`, `expressions.cxx` checks `left.kind == typekind::FLOAT || right.kind == typekind::FLOAT` — since `Type::referenceTo(FLOAT)` keeps `kind == FLOAT`, this happens to work for references, though `leftValue.kind` would be clearer.
3. **Reference parameters in `callExpr`:**
   - When `parameterType.isRef` is `true`, the argument must satisfy `isLValue(*call->arguments[i])` AND `tktype::isCompatible(parameterType.valueType(), argumentType.valueType())`.
   - When `parameterType.isRef` is `false`, `tktype::isCompatible(parameterType, argumentType)` is checked **without** unwrapping `argumentType.valueType()`. Therefore, passing a variable declared as `int&` to a parameter of type `int` fails type checking!
4. **Const enforcement on `assignmentExpr`:** Only direct assignments to a `const` variable (possibly wrapped in parentheses `(c) = 1`) are blocked. Mutating through a pointer (`ptr int p = &c; *p = 1;`) is **not** blocked because `const` is not part of `Type`.
5. **`assignmentExpr` does not re-check `isLValue(target)`:** It relies on `parser::isAssignmentTarget()` having already rejected invalid targets.
6. **Compound assignment `int += float`:** Rejected because `resultType` is `FLOAT`, which fails `isCompatible(INTEGER, FLOAT)`.

## 5. Public API and Interfaces

`Type analyzer::analyzeExpression(const Expr& expression)` is a `private` helper invoked by `analyzeStatement` and `analyzeVariable`.

## 6. Examples and Usage Scenarios

```text
fn int f(int& r) { return r; }
fn int main() {
    int x = 1;
    int& a = x;
    int y = f(x);   // valid: x is lvalue of type int
    // f(1);        // error: literal is not an lvalue
    // delete 5;    // error: delete requires a pointer operand
    return y;
}
```

## 7. Limitations

- **No indirect function calls:** `callExpr::callee` must be a `VariableExpr` naming a declared `FUNCTION`.
- **Reference-to-value argument bug:** Passing an `int&` variable to an `int` parameter fails because `argumentType` is not unwrapped with `valueType()` in the non-ref branch of `callExpr`.
- **`new ptr void(...)` rejected** due to missing `!allocatedType.isPtr` check.
- **No pointer arithmetic** (`p + 1` fails because `isNumeric(ptr T)` is `false`).
- **No `delete` double-free or UAF checking** in semantic analysis (intended for Safetifier/SAIR).

---

**Related:** [Semantic Analyzer](analyzer.md) · [Type System](type-system.md) · [Statements and Variables](statements-and-variables.md)
