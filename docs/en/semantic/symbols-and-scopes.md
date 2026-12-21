# Symbols and Scopes

**Language:** English | [Українська](../../uk/semantic/symbols-and-scopes.md)

---

## 1. Introduction

**Location:** `compiler/tkc_static_analysis/semantic/symbol/symbol.{hxx,cxx}` and `symboltable/smbtable.hxx`, `symboltable/smb.cxx`  
**Linked into:** `tkc_semantic`

This module stores declared variables, parameters, and functions across nested lexical scopes and tracks `referentScopeDepth` to support reference-lifetime checks.

## 2. Purpose and Responsibilities

- Represent variables, functions, and parameters with `struct symbol`.
- Maintain a lexical scope stack (`smbTable::scopes`) starting with the global scope at depth `0`.
- Prevent redeclaration within the same scope while permitting shadowing of outer scopes.
- Preserve `referentScopeDepth` across chained reference aliases.

## 3. Architecture

```mermaid
flowchart TD
    S0["scopes[0] — Global scope (depth = 0)\nfunctions, global vars"]
    S1["scopes[1] — Function scope (depth = 1)\nparameters, local vars"]
    S2["scopes[2] — Nested block / for scope (depth = 2)"]
    S2 --> S1 --> S0
```

`lookup(name)` searches `scopes` in reverse order (`rbegin()` → `rend()`), returning the innermost match. `lookupcurrent(name)` searches only `scopes.back()`.

## 4. Internal Implementation

### 4.1 `symbol` (`symbol/symbol.hxx`)

| Field | Type | Meaning |
|---|---|---|
| `name` | `std::string` | Declared identifier |
| `kind` | `symbolKind` | `VARIABLE`, `FUNCTION`, or `PARAMETER` |
| `type` | `Type` | Variable/parameter type, or **return type** for `FUNCTION` |
| `parameterTypes` | `std::vector<Type>` | Ordered parameter types (functions only) |
| `isconst` | `bool` | `true` for `const` variable declarations |
| `scopeDepth` | `unsigned long` | Assigned automatically by `smbTable::declare()` as `scopes.size() - 1` |
| `referentScopeDepth` | `unsigned long` | For non-references: set to `scopeDepth` by `declare()`. For references: preserved from caller so reference aliases inherit the original target's depth |

Two constructors exist:
- `symbol(name, kind, type, isConst = false)` — for variables and parameters.
- `symbol(name, returnType, parameterTypes)` — sets `kind = symbolKind::FUNCTION` and moves `parameterTypes`.

### 4.2 `smbTable` (`symboltable/smbtable.hxx`, `smb.cxx`)

| Method | Behavior |
|---|---|
| `smbTable()` | Pushes initial global scope (`scopes.emplace_back()`) |
| `enterscope()` | Pushes an empty `std::unordered_map<std::string, symbol>` |
| `exitscope()` | Pops the innermost scope **only if** `scopes.size() > 1` (never pops global scope) |
| `declare(const symbol&)` | Copies `sym`, sets `stored.scopeDepth = scopes.size() - 1`, copies `scopeDepth` to `referentScopeDepth` if `!stored.type.isRef`, and inserts via `emplace` into `scopes.back()`. Returns `false` if duplicate or `scopes` is empty |
| `lookup(const std::string&)` | Reverse-iterates `scopes`; returns raw `symbol*` or `nullptr` |
| `lookupcurrent(const std::string&)` | Searches only `scopes.back()`; returns raw `symbol*` or `nullptr` |
| `currentScopeDepth() const` | Returns `scopes.empty() ? 0 : scopes.size() - 1` |

### 4.3 Pointer Lifetime Invariant

`lookup()` and `lookupcurrent()` return raw pointers directly into `std::unordered_map` buckets. `std::unordered_map` guarantees pointer stability across insertions (even on rehash), **but** pointers are invalidated if `exitscope()` destroys the owning scope map.

### 4.4 Complexity

- `declare` / `lookupcurrent`: $O(1)$ average (hash map insert/find).
- `lookup`: $O(d)$ average where $d$ is current nesting depth.

## 5. Public API and Interfaces

- `enum class symbolKind { VARIABLE, FUNCTION, PARAMETER }`
- `struct symbol`
- `class smbTable`

## 6. Examples and Usage Scenarios

```cpp
smbTable table;                        // depth = 0
table.declare(symbol("g", symbolKind::VARIABLE, Type{typekind::INTEGER}));
table.enterscope();                    // depth = 1
symbol* found = table.lookup("g");     // depth 0 symbol
symbol* local = table.lookupcurrent("g"); // nullptr (not in depth 1)
table.exitscope();                     // back to depth 0
```

## 7. Limitations

- **Case-sensitive include defect:** `symbol.hxx` has `#include "../Type/type.hxx"` (capital `T` vs lowercase `type/`).
- **No function overloading:** Functions are keyed solely by `name` in the same namespace as variables.
- **No symbol source locations.**
- **No `const` tracking on `parameterTypes` or function return types.**
- **Silent no-op on underflow:** `exitscope()` silently does nothing when only the global scope remains.

---

**Related:** [Semantic Index](index.md) · [Type System](type-system.md) · [Semantic Analyzer](analyzer.md) · [Statements and Variables](statements-and-variables.md)
