# Semantic Analyzer

**Language:** English | [Українська](../../uk/semantic/analyzer.md)

---

## 1. Introduction

**Location:** `compiler/tkc_static_analysis/semantic/analyzer/analyzer.{hxx,cxx}`  
**Split implementation files:** `expressions.cxx`, `statements.cxx`, `variables.cxx`  
**CMake target:** `tkc_semantic`

`class analyzer` drives AST semantic validation, tracking the symbol table, current function return type, error count, and entry-point rules.

## 2. Purpose and Responsibilities

- Reset analyzer state for each `mainanalyzer(const program&)` call.
- Validate all top-level statements in declaration order (single pass).
- Validate function declarations, parameter uniqueness/types, and definite return paths for non-`void` functions.
- Convert syntactic `typeinfo` to semantic `Type` via `resolvetype()`.
- Enforce the `fn int main()` entry-point contract.
- Provide `isLValue`, `isBool`, `isVoid`, `isNumeric`, and `reportError` helpers.

## 3. Architecture

Internal state of `class analyzer`:

| Field | Type | Role |
|---|---|---|
| `symbols` | `smbTable` | Scoped declarations |
| `currentReturnType` | `Type` | Active function's return type (`INVALID` at global scope) |
| `insideFunction` | `bool` | Saved/restored in `analyzeFunction` (currently never read) |
| `loopDepth` | `size_t` | Reset in `mainanalyzer` (currently never incremented or read) |
| `errorCount` | `size_t` | Incremented by `reportError` |

```mermaid
flowchart TD
    MA["mainanalyzer(ast)"] --> RESET["reset symbols, currentReturnType, insideFunction, loopDepth, errorCount"]
    RESET --> LOOP["for each top-level stmt"]
    LOOP --> STMT["analyzeStatement(*stmt)"]
    STMT --> FN["analyzeFunction"]
    STMT --> VAR["analyzeVariable"]
    STMT --> EX["analyzeExpression"]
    LOOP --> EP["entryPoint(ast)"]
    EP --> RET["return valid && errorCount == 0"]
```

## 4. Internal Implementation

### 4.1 `mainanalyzer(const program& ast)`

1. Resets `symbols = smbTable{}`, `currentReturnType = Type{INVALID}`, `insideFunction = false`, `loopDepth = 0`, `errorCount = 0`.
2. Loops through `ast.statements`, reporting `"Null statement in program"` on null pointers and calling `analyzeStatement(*statement)` otherwise.
3. Calls `entryPoint(ast)`.
4. Returns `valid && errorCount == 0`.

### 4.2 `analyzeFunction(const fnstmt& function)`

1. Resolves `returnType = resolvetype(function.returnType)`; rejects `INVALID`.
2. Rejects duplicate name in the **current** scope (`symbols.lookupcurrent(name)`).
3. Resolves all parameter types; rejects `INVALID` or plain `VOID` (`isVoid(parameterType)`). If any parameter type fails, returns `false` without declaring the function.
4. Declares the function symbol in the enclosing scope **before** analyzing its body (enabling direct recursion).
5. Saves/updates `currentReturnType` and `insideFunction`, calls `symbols.enterscope()`.
6. Declares each parameter (`symbolKind::PARAMETER`), rejecting duplicate parameter names.
7. Analyzes each body statement.
8. If `!isVoid(returnType)`, verifies that at least one top-level body statement satisfies `statementAlwaysReturns(*statement)`.
9. Calls `symbols.exitscope()` and restores `currentReturnType` and `insideFunction`.

### 4.3 `statementAlwaysReturns(const stmt&)`

Conservative definite-return checker:
- `returnstmt` → `true`
- `Blockstmt` → `true` if **any** child statement always returns
- `Ifstmt` → `true` iff both `thenBranch` and `elseBranch` exist and both always return
- Everything else (`whileStmt`, `forStmt`, etc.) → `false`

### 4.4 `resolvetype(const typeinfo&)`

1. Maps `baseType.TokenType`: `INTEGERTYPE`, `FLOATTYPE`, `CHARTYPE`, `BOOLTYPE`, `VOIDTYPE`; anything else returns `INVALID`.
2. Wraps `Type::pointerTo(result)` `type.pointerDepth` times.
3. If `type.isref`, wraps `Type::referenceTo(result)` and rejects via `!result.isValidReference()` (disallowing `void&`).

### 4.5 `entryPoint(const program& ast)`

- Scans **top-level** `ast.statements` for `fnstmt` with `name.lexeme == "main"`.
- Rejects multiple `main` functions (`"Multiple entry points found"`).
- Rejects missing `main` (`"Entry point 'main' not found"`).
- Requires `returnType.kind == typekind::INTEGER && !returnType.isPtr && !returnType.isRef`.
- Requires `mainFunction->parameters.empty()`.

### 4.6 Helper Predicates

- `isLValue(const Expr&)`: `true` for `VariableExpr`, `UnaryExpr` with `tokenType::MULTIPLY`, or `groupingExpr` wrapping an lvalue.
- `isBool(Type)`: unwraps `valueType()`, checks `!isPtr && !isRef && kind == BOOL`.
- `isVoid(Type)`: checks `kind == VOID && !isPtr && !isRef` (does **not** unwrap refs; `void&` is already disallowed).
- `isNumeric(Type)`: unwraps `valueType()`, checks `!isPtr && !isRef && (INTEGER || FLOAT)`.
- `reportError(const std::string&)`: prints `"Semantic error: " + message` to `std::cerr` and increments `errorCount`.

## 5. Public API and Interfaces

| Symbol | Visibility | Signature |
|---|---|---|
| `analyzer::mainanalyzer` | Public | `bool mainanalyzer(const program& ast)` |

All other methods are `private`.

## 6. Examples and Usage Scenarios

```cpp
analyzer sem;
if (!sem.mainanalyzer(ast)) {
    // Errors were printed to std::cerr
}
```

Because `mainanalyzer` runs in a single top-down pass, a function `foo` calling `bar` declared **later** in the file reports `"undefined function: bar"`.

## 7. Limitations

- **Single-pass ordering:** No forward declarations or pre-pass for top-level functions; mutual recursion is unsupported.
- **No diagnostics engine integration:** Writes directly to `std::cerr` without file/line/column or `tkc_diagnostics`.
- **Unused fields:** `insideFunction` and `loopDepth` are never consulted (and `break`/`continue` do not exist).
- **Non-void `void` function caveat:** `analyzeFunction` accepts `fn void f()` inside nested scopes as well as global scope because `analyzeStatement` allows `fnstmt` anywhere.
- **Case-sensitive include defect:** `analyzer.hxx` uses `#include "Type/type.hxx"` (capital `T` vs `type/`).

---

**Related:** [Semantic Index](index.md) · [Expression Analysis](expressions.md) · [Statements and Variables](statements-and-variables.md) · [Symbols and Scopes](symbols-and-scopes.md)
