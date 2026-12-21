# Semantic Type System

**Language:** English | [Українська](../../uk/semantic/type-system.md)

---

## 1. Introduction

**Location:** `compiler/tkc_static_analysis/semantic/type/type.{hxx,cxx}`  
**Linked into:** `tkc_semantic`

The semantic type system provides the recursive `Type` representation, pointer/reference constructors, string formatting, and structural type compatibility checking. It is independent of AST `typeinfo` and IR `IRType`.

## 2. Purpose and Responsibilities

- Represent primitive, pointer, reference, `string`, `nullptr`, and `invalid` types.
- Recursively construct pointer chains (`ptr ptr T`) and single-level references (`T&`).
- Unwrap references via `valueType()` and validate reference targets via `isValidReference()`.
- Determine strict compatibility between expected and actual types via `tktype::isCompatible`.

## 3. Architecture

```cpp
enum class typekind {
    INTEGER, FLOAT, CHAR, BOOL, VOID, STRING, NULLPTR, INVALID
};

struct Type {
    typekind kind = typekind::INVALID;
    bool isPtr = false;
    bool isRef = false;
    std::shared_ptr<Type> pointeeType;
    ...
};
```

Because `pointeeType` is a `std::shared_ptr<Type>`, copying a `Type` is cheap and safe, and deeply nested pointers share immutable inner nodes.

## 4. Internal Implementation

### 4.1 Factory and Helper Methods on `Type`

| Method | Behavior |
|---|---|
| `Type::pointerTo(const Type& pointee)` | Sets `kind = pointee.kind`, `isPtr = true`, `isRef = false`, `pointeeType = std::make_shared<Type>(pointee)` |
| `Type::referenceTo(const Type& referred)` | Sets `kind = referred.kind`, `isRef = true`, `isPtr = false`, `pointeeType = std::make_shared<Type>(referred)` |
| `isReference() const` | Returns `isRef && pointeeType != nullptr` |
| `isValidReference() const` | Returns `false` if `!isRef \|\| !pointeeType`; unwraps `referred = pointeeType->valueType()`; checks `referred.kind != VOID && referred.kind != INVALID && !referred.isRef` |
| `valueType() const` | Recursively unwraps `pointeeType->valueType()` while `isRef && pointeeType`; otherwise returns `*this` |
| `operator==` / `operator!=` | Compares `kind`, `isPtr`, `isRef`, nullness of `pointeeType`, and recursively `*pointeeType == *other.pointeeType` |

**Subtle invariant:** `Type::pointerTo(Type{INTEGER})` sets the outer node's `kind` to `INTEGER` *and* sets `isPtr = true`. Therefore, callers must **always** check `isPtr`/`isRef` before inspecting `kind` (for example, `analyzer::isVoid` explicitly checks `!type.isPtr && !type.isRef`).

### 4.2 `tktype::typeToString(const Type&)`

- If `isPtr`: returns `"invalid pointer"` if `!pointeeType`, else `"ptr " + typeToString(*pointeeType)`.
- If `isRef`: returns `"invalid reference"` if `!pointeeType`, else `typeToString(*pointeeType) + "&"`.
- Otherwise maps `typekind`: `STRING → "string"`, `INTEGER → "int"`, `FLOAT → "float"`, `CHAR → "char"`, `BOOL → "bool"`, `VOID → "void"`, `NULLPTR → "nullptr"`, default `"invalid"`.

### 4.3 `tktype::isCompatible(expected, actual)` Matrix

| `expected` | `actual` | Result |
|---|---|---|
| `ptr T` (`isPtr && !isRef && pointeeType`) | `nullptr` (`kind==NULLPTR && !isPtr && !isRef`) | `true` |
| `nullptr` | `ptr T` | `true` |
| `ptr T` | `ptr U` | Recursive `isCompatible(T, U)` (false if either `pointeeType` null) |
| `T&` | `U&` | Recursive `isCompatible(T, U)` (false if either `pointeeType` null) |
| `ptr T` | `T` or `T&` | `false` (`isPtr`/`isRef` mismatch) |
| `T&` | `T` | `false` (callers must unwrap with `valueType()` if desired) |
| `int` | `float` | `false` (no implicit numeric coercion) |
| `ptr int` | `ptr void` | `false` (no `void*` implicit conversion) |
| `T` (primitive) | `U` (primitive) | `expected.kind == actual.kind` |

**Edge case:** Notice `isCompatible(Type{NULLPTR}, Type{NULLPTR})` returns `true` via `expected.kind == actual.kind` at the bottom, and `isCompatible(Type{INVALID}, Type{INVALID})` also returns `true`! Callers must filter out `typekind::INVALID` before calling `isCompatible`.

### 4.4 Complexity

$O(d)$ time and stack depth where $d$ is pointer/reference nesting depth for `valueType`, `operator==`, `typeToString`, and `isCompatible`.

## 5. Public API and Interfaces

- `enum class typekind`
- `struct Type`
- `std::string tktype::typeToString(const Type& type)`
- `bool tktype::isCompatible(const Type& expected, const Type& actual)`

## 6. Examples and Usage Scenarios

```cpp
Type i = Type{typekind::INTEGER};
Type pi = Type::pointerTo(i);       // "ptr int"
Type ppi = Type::pointerTo(pi);     // "ptr ptr int"
Type ri = Type::referenceTo(i);     // "int&"

bool ok1 = tktype::isCompatible(pi, Type{typekind::NULLPTR}); // true
bool ok2 = tktype::isCompatible(ri, i);                       // false
bool ok3 = tktype::isCompatible(ri.valueType(), i);           // true
```

## 7. Limitations

- **No `const` qualifier on `Type`:** Constness lives on `symbol::isconst`, so `ptr const int` cannot be expressed.
- **No function pointer/callable type in `typekind`.**
- **No user-defined or aggregate types (structs, arrays).**
- **`INVALID == INVALID`:** `isCompatible` does not reject `typekind::INVALID` operands.
- **Case-sensitive include bug in consumers:** `symbol.hxx` and `analyzer.hxx` include `"../Type/type.hxx"` and `"Type/type.hxx"` with capital `T`, while the directory is lowercase `type/`. This fails on case-sensitive filesystems (Linux).

---

**Related:** [Semantic Index](index.md) · [Symbols and Scopes](symbols-and-scopes.md) · [Semantic Analyzer](analyzer.md) · [Types and Memory Model](../language/types-and-memory-model.md)
