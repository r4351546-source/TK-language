# Statements and Variables

**Language:** English | [Українська](../../uk/semantic/statements-and-variables.md)

---

## 1. Introduction

**Location:** `compiler/tkc_static_analysis/semantic/analyzer/{statements.cxx, variables.cxx}`  
**Methods:** `analyzer::analyzeStatement(const stmt&)` and `analyzer::analyzeVariable(const varDeclStmt&)`

These translation units implement statement-level control-flow validation, lexical scope transitions, `return` checking (including escaping local references), and variable/heap-variable declarations.

## 2. Purpose and Responsibilities

- Dispatch all 8 `stmt` subclasses.
- Enforce `bool` conditions for `if`, `while`, and `for`.
- Manage nested scopes for `Blockstmt` and `forStmt`.
- Reject returns outside functions, missing/extra return values, incompatible return types, and returning references to local variables (`referentDepth > 0`).
- Validate variable declarations, `const`/reference initializer requirements, heap-allocated variable declarations, and reference aliasing lifetime metadata.

## 3. Architecture

`analyzeStatement` calls `analyzeVariable` for `varDeclStmt`, `analyzeFunction` for `fnstmt`, and `analyzeExpression` for expression operands and conditions.

## 4. Internal Implementation

### 4.1 Statement Dispatch (`statements.cxx`)

| AST node | Scope pushed? | Validation performed |
|---|---|---|
| `varDeclStmt` | No | Delegates to `analyzeVariable` |
| `fnstmt` | Inside `analyzeFunction` | Delegates to `analyzeFunction` |
| `Blockstmt` | Yes | Iterates children, reports null statements, exits scope |
| `Ifstmt` | No (body block pushes own scope) | Non-null condition must satisfy `isBool`; analyzes `thenBranch` and optional `elseBranch` |
| `whileStmt` | No | Non-null condition must satisfy `isBool`; analyzes optional `body` |
| `forStmt` | Yes | Analyzes optional `initializer`, optional `condition` (`isBool`), optional `increment` (not `INVALID`), optional `body`; exits scope |
| `expressionstmt` | No | Non-null `expression`; valid iff type != `INVALID` |
| `returnstmt` | No | See §4.2 |

### 4.2 `returnstmt` Validation

1. Rejects if `currentReturnType.kind == typekind::INVALID` (`"return statement outside function"`).
2. If `!returnNode->value`: requires `currentReturnType.kind == typekind::VOID`.
3. If `returnNode->value`:
   - Analyzes `valueType`; rejects `INVALID`.
   - Rejects if `currentReturnType.kind == typekind::VOID`.
   - If `currentReturnType.isRef`:
     - Requires `isLValue(*returnNode->value)`.
     - Unwraps `groupingExpr` wrappers; if the target is a `VariableExpr`, looks up the symbol and computes `referentDepth = found->type.isRef ? found->referentScopeDepth : found->scopeDepth`. Rejects if `referentDepth > 0` (`"Cannot return reference to local variable"`).
   - Checks `tktype::isCompatible(currentReturnType, valueType)`.

**Subtle edge case:** For `return x;` inside a function returning `int&`, step 3 checks `tktype::isCompatible(int&, int)` — because `valueType` is **not** unwrapped/wrapped as a reference for plain variable `x`, returning a global `int` by `int&` fails `isCompatible` (only returning an existing `int&` referencing a global passes!).

### 4.3 `analyzeVariable(const varDeclStmt&)` (`variables.cxx`)

1. Rejects empty name.
2. Resolves `variableType = resolvetype(variable.type)`; rejects `INVALID` and plain `VOID` (allows `ptr void`).
3. Rejects redeclaration in current scope via `symbols.lookupcurrent(name)`.
4. Requires an initializer if `variable.isconst` or `variableType.isRef`.
5. **Heap declaration branch (`variable.isHeapAllocated`):**
   - Requires `variableType.isPtr && variableType.pointeeType` and non-null initializer.
   - Rejects plain `VOID` pointee (`allocatedType.kind == VOID && !allocatedType.isPtr`).
   - Checks `tktype::isCompatible(allocatedType, initializerType)`.
6. **Regular initializer branch (`else if (variable.initializer)`):**
   - **Verified control-flow bug in reference lifetime check:** Inside `if (variableType.isRef)`, the lifetime check block (`targetLifetime > symbols.currentScopeDepth()`) is mistakenly placed **inside** `if (!isLValue(*variable.initializer))` right before `return false;`. Therefore, valid lvalue references skip that block entirely, while invalid non-lvalue references run it before returning `false`.
   - Analyzes `initializerType` and compares `tktype::isCompatible(variableType.valueType(), initializerType.valueType())`.
7. Constructs `symbol`, and if `variableType.isRef`, unwraps `groupingExpr` and propagates `referentScopeDepth` from the target symbol (preserving the original non-ref target's depth through alias chains `int& b = a;`).
8. Inserts via `symbols.declare(variableSymbol)`.

## 5. Public API and Interfaces

Both methods are `private` members of `class analyzer` in `analyzer.hxx`.

## 6. Examples and Usage Scenarios

```text
int g = 1;
fn int& bad() {
    int local = 2;
    return local; // Error: "Cannot return reference to local variable"
}
fn int main() {
    int a = 5;
    int& b = a;   // b.referentScopeDepth = a.scopeDepth (1)
    int& c = b;   // c.referentScopeDepth = b.referentScopeDepth (1)
    return 0;
}
```

## 7. Limitations

- **Misplaced reference-lifetime block in `analyzeVariable`:** The `targetLifetime > symbols.currentScopeDepth()` check executes only inside `if (!isLValue(*variable.initializer))`.
- **No `const` enforcement on reference initialization:** `const int c = 1; int& r = c;` is allowed because `const` is not tracked on `Type` or checked in `analyzeVariable`.
- **Return-by-reference compatibility mismatch:** `isCompatible(currentReturnType, valueType)` rejects returning a global non-ref `int` from `fn int& f()`.
- **No uninitialized-variable read checking.**
- **No definite-assignment or dead-code analysis.**
- **`return` in `void` ref check:** `currentReturnType.kind == typekind::VOID` assumes `void` pointers were handled carefully (safe since `resolvetype` forbids `void&` and `ptr void` has `isPtr = true`, wait: `Type::pointerTo(VOID)` keeps `kind == VOID`! So returning a value from a function returning `ptr void` triggers `"void function cannot return a value"` because `statements.cxx` checks `currentReturnType.kind == typekind::VOID` instead of `isVoid(currentReturnType)`!).

---

**Related:** [Semantic Analyzer](analyzer.md) · [Expression Analysis](expressions.md) · [Symbols and Scopes](symbols-and-scopes.md) · [Verified Issues](../development/verified-issues.md)
