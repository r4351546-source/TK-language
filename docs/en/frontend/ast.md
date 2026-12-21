# Abstract Syntax Tree (AST)

**Language:** English | [Українська](../../uk/frontend/ast.md)

---

## 1. Introduction

**Location:** `compiler/tkc_frontend/ast/{ast,exprs,stmts}.hxx`  
**Build model:** Header-only (exposed through `tkc_includes`)

The AST defines the syntactic tree produced by `parser` and consumed by `semantic::analyzer`. It is completely independent of `semantic::Type` and `IRModule`.

## 2. Purpose and Responsibilities

- Represent TK Language expressions, statements, declarations, and syntactic types (`typeinfo`).
- Guarantee deterministic tree ownership using `std::unique_ptr`.
- Preserve source tokens (`token`) inside nodes where identifiers, operators, or literal values are needed.

## 3. Architecture

```mermaid
classDiagram
    class Expr { <<abstract>> +~Expr() }
    class LiteralExpr { +token value }
    class VariableExpr { +ExprPtr target +token name }
    class BinaryExpr { +ExprPtr left +token op +ExprPtr right }
    class UnaryExpr { +token op +ExprPtr right }
    class groupingExpr { +ExprPtr expression }
    class assignmentExpr { +ExprPtr target +token op +ExprPtr value }
    class callExpr { +ExprPtr callee +vector~ExprPtr~ arguments }
    class newExpr { +typeinfo allocatedType +ExprPtr initializer }
    class delExpr { +ExprPtr operand }
    Expr <|-- LiteralExpr
    Expr <|-- VariableExpr
    Expr <|-- BinaryExpr
    Expr <|-- UnaryExpr
    Expr <|-- groupingExpr
    Expr <|-- assignmentExpr
    Expr <|-- callExpr
    Expr <|-- newExpr
    Expr <|-- delExpr

    class stmt { <<abstract>> +~stmt() }
    class Blockstmt { +vector~stmtptr~ statements }
    class Ifstmt { +ExprPtr condition +stmtptr thenBranch +stmtptr elseBranch }
    class varDeclStmt { +token name +typeinfo type +ExprPtr initializer +bool isconst +bool isHeapAllocated }
    class whileStmt { +ExprPtr condition +stmtptr body }
    class expressionstmt { +ExprPtr expression }
    class forStmt { +stmtptr initializer +ExprPtr condition +ExprPtr increment +stmtptr body }
    class returnstmt { +ExprPtr value }
    class fnstmt { +token name +typeinfo returnType +vector~parameters~ parameters +vector~stmtptr~ body }
    stmt <|-- Blockstmt
    stmt <|-- Ifstmt
    stmt <|-- varDeclStmt
    stmt <|-- whileStmt
    stmt <|-- expressionstmt
    stmt <|-- forStmt
    stmt <|-- returnstmt
    stmt <|-- fnstmt
```

## 4. Internal Implementation

### 4.1 Ownership Aliases

- `using ExprPtr = std::unique_ptr<Expr>;`
- `using stmtptr = std::unique_ptr<stmt>;`

Both `Expr` and `stmt` declare `virtual ~...() = default;`, enabling polymorphic dispatch via `dynamic_cast` in `parser::isAssignmentTarget`, `analyzer::analyzeExpression`, `analyzer::analyzeStatement`, `analyzer::entryPoint`, and `analyzer::statementAlwaysReturns`.

### 4.2 Syntactic Type Descriptor (`typeinfo`)

```cpp
struct typeinfo {
    token baseType;
    unsigned pointerDepth = 0;
    bool isref = false;
};
```

- `pointerDepth` encodes repeated `ptr` prefixes (`ptr ptr int` → `pointerDepth = 2`).
- `isref` encodes a trailing `&`.

### 4.3 Expression Nodes (`exprs.hxx`)

| Node | Fields | Notes |
|---|---|---|
| `LiteralExpr` | `token value` | Holds `INTEGER_LITERAL`, `FLOAT_LITERAL`, `STRING_LITERAL`, `CHAR_LITERAL`, `TRUE`, `FALSE`, `NULLPTR` |
| `VariableExpr` | `ExprPtr target; token name;` | `target` is never populated by `parser` (unused field) |
| `BinaryExpr` | `ExprPtr left; token op; ExprPtr right;` | Used for arithmetic, comparison, equality, `&&`, `||` |
| `UnaryExpr` | `token op; ExprPtr right;` | Used for `!`, `-`, `+`, `&`, prefix `*`, **and** postfix `*` |
| `groupingExpr` | `ExprPtr expression;` | Preserves parentheses `(expr)` |
| `assignmentExpr` | `ExprPtr target; token op; ExprPtr value;` | Handles `=`, `+=`, `-=`, `*=`, `/=` |
| `callExpr` | `ExprPtr callee; std::vector<ExprPtr> arguments;` | Function calls |
| `newExpr` | `typeinfo allocatedType; ExprPtr initializer;` | `new T(expr)` |
| `delExpr` | `ExprPtr operand;` | `delete expr` |

### 4.4 Statement and Top-Level Nodes (`stmts.hxx`)

| Node | Fields | Notes |
|---|---|---|
| `Blockstmt` | `std::vector<stmtptr> statements;` | `{ ... }` |
| `Ifstmt` | `ExprPtr condition; stmtptr thenBranch; stmtptr elseBranch;` | `elseBranch` may be `nullptr` |
| `varDeclStmt` | `token name; typeinfo type; ExprPtr initializer; bool isconst = false; bool isHeapAllocated = false;` | `isHeapAllocated` set by `heapAllocationDeclaration()` |
| `whileStmt` | `ExprPtr condition; stmtptr body;` | `while (cond) body` |
| `expressionstmt` | `ExprPtr expression;` | `expr;` |
| `forStmt` | `stmtptr initializer; ExprPtr condition; ExprPtr increment; stmtptr body;` | Any of `initializer`, `condition`, `increment` may be `nullptr` |
| `returnstmt` | `ExprPtr value;` | `value` is `nullptr` for `return;` |
| `parameters` | `typeinfo type; token name;` | Not a `stmt` subclass; value element inside `fnstmt::parameters` |
| `fnstmt` | `token name; typeinfo returnType; std::vector<parameters> parameters; std::vector<stmtptr> body;` | Function declaration |
| `program` | `std::vector<stmtptr> statements;` | Root container returned by `parser::mainparse()` |

## 5. Public API and Interfaces

Include `ast/ast.hxx` to pull in both `exprs.hxx` and `stmts.hxx`.

## 6. Examples and Usage Scenarios

For `int x = 1 + 2;`, `parser::mainparse()` yields:
- `program.statements[0]` → `varDeclStmt { name="x", type={INTEGERTYPE, 0, false}, initializer=BinaryExpr(LiteralExpr(1), PLUS, LiteralExpr(2)), isconst=false, isHeapAllocated=false }`.

## 7. Limitations

- **No source locations on AST nodes:** Diagnostics cannot point to exact line/column numbers from the AST.
- **No visitor interface:** Consumers rely on chains of `dynamic_cast`.
- **Missing explicit `#include <vector>`** in `exprs.hxx` and `stmts.hxx` (transitively supplied by `lexer/lexer.hxx`).
- **Stale file comment:** `exprs.hxx` line 2 says `compiler/parser/ast.hxx`.
- **Inconsistent naming:** Mixes `PascalCase`, `camelCase`, and lowercase (`Blockstmt`, `Ifstmt`, `varDeclStmt`, `expressionstmt`, `returnstmt`, `fnstmt`).
- **Unused field:** `VariableExpr::target` is never written or read anywhere in the repository.

---

**Related:** [Frontend Index](index.md) · [Parser](parser.md) · [Semantic Analyzer](../semantic/analyzer.md)
