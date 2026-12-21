# Абстрактне синтаксичне дерево (AST)

**Мова:** Українська | [English](../../en/frontend/ast.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_frontend/ast/{ast,exprs,stmts}.hxx`  
**Модель збирання:** лише заголовкові файли (доступні через `tkc_includes`)

AST визначає синтаксичне дерево, яке створює `parser` і споживає `semantic::analyzer`. Воно повністю незалежне від `semantic::Type` та `IRModule`.

## 2. Призначення та відповідальність

- Представляти вирази, інструкції, оголошення та синтаксичні типи (`typeinfo`) мови TK.
- Забезпечувати детерміноване володіння вузлами через `std::unique_ptr`.
- Зберігати вихідні токени (`token`) у вузлах, де потрібні ідентифікатори, оператори або значення літералів.

## 3. Архітектура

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

## 4. Внутрішня реалізація

### 4.1 Псевдоніми володіння

- `using ExprPtr = std::unique_ptr<Expr>;`
- `using stmtptr = std::unique_ptr<stmt>;`

Обидва базові типи `Expr` і `stmt` мають `virtual ~...() = default;`, що дає змогу використовувати `dynamic_cast` у `parser::isAssignmentTarget`, `analyzer::analyzeExpression`, `analyzer::analyzeStatement`, `analyzer::entryPoint` та `analyzer::statementAlwaysReturns`.

### 4.2 Синтаксичний дескриптор типу (`typeinfo`)

```cpp
struct typeinfo {
    token baseType;
    unsigned pointerDepth = 0;
    bool isref = false;
};
```

- `pointerDepth` зберігає кількість префіксів `ptr` (`ptr ptr int` → `pointerDepth = 2`).
- `isref` позначає наявність суфікса `&`.

### 4.3 Вузли виразів (`exprs.hxx`)

| Вузол | Поля | Примітки |
|---|---|---|
| `LiteralExpr` | `token value` | Зберігає `INTEGER_LITERAL`, `FLOAT_LITERAL`, `STRING_LITERAL`, `CHAR_LITERAL`, `TRUE`, `FALSE`, `NULLPTR` |
| `VariableExpr` | `ExprPtr target; token name;` | Поле `target` ніколи не заповнюється у `parser` (не використовується) |
| `BinaryExpr` | `ExprPtr left; token op; ExprPtr right;` | Для арифметики, порівнянь, рівності, `&&`, `||` |
| `UnaryExpr` | `token op; ExprPtr right;` | Для `!`, `-`, `+`, `&`, префіксного `*` **і** постфіксного `*` |
| `groupingExpr` | `ExprPtr expression;` | Зберігає дужки `(expr)` |
| `assignmentExpr` | `ExprPtr target; token op; ExprPtr value;` | Обробляє `=`, `+=`, `-=`, `*=`, `/=` |
| `callExpr` | `ExprPtr callee; std::vector<ExprPtr> arguments;` | Виклики функцій |
| `newExpr` | `typeinfo allocatedType; ExprPtr initializer;` | `new T(expr)` |
| `delExpr` | `ExprPtr operand;` | `delete expr` |

### 4.4 Вузли інструкцій та корінь програми (`stmts.hxx`)

| Вузол | Поля | Примітки |
|---|---|---|
| `Blockstmt` | `std::vector<stmtptr> statements;` | `{ ... }` |
| `Ifstmt` | `ExprPtr condition; stmtptr thenBranch; stmtptr elseBranch;` | `elseBranch` може бути `nullptr` |
| `varDeclStmt` | `token name; typeinfo type; ExprPtr initializer; bool isconst = false; bool isHeapAllocated = false;` | `isHeapAllocated` встановлюється у `heapAllocationDeclaration()` |
| `whileStmt` | `ExprPtr condition; stmtptr body;` | `while (cond) body` |
| `expressionstmt` | `ExprPtr expression;` | `expr;` |
| `forStmt` | `stmtptr initializer; ExprPtr condition; ExprPtr increment; stmtptr body;` | `initializer`, `condition` і `increment` можуть бути `nullptr` |
| `returnstmt` | `ExprPtr value;` | `value == nullptr` для `return;` |
| `parameters` | `typeinfo type; token name;` | Не є підкласом `stmt`; елемент вектора `fnstmt::parameters` |
| `fnstmt` | `token name; typeinfo returnType; std::vector<parameters> parameters; std::vector<stmtptr> body;` | Оголошення функції |
| `program` | `std::vector<stmtptr> statements;` | Кореневий контейнер, який повертає `parser::mainparse()` |

## 5. Публічний API та інтерфейси

Підключення `ast/ast.hxx` вмикає обидва файли `exprs.hxx` і `stmts.hxx`.

## 6. Приклади та сценарії використання

Для `int x = 1 + 2;` метод `parser::mainparse()` повертає:
- `program.statements[0]` → `varDeclStmt { name="x", type={INTEGERTYPE, 0, false}, initializer=BinaryExpr(LiteralExpr(1), PLUS, LiteralExpr(2)), isconst=false, isHeapAllocated=false }`.

## 7. Обмеження

- **Немає позицій у файлі на вузлах AST:** діагностика не може вказати точний рядок і колонку з AST.
- **Немає патерну Visitor:** споживачі покладаються на ланцюжки `dynamic_cast`.
- **Відсутній явний `#include <vector>`** у `exprs.hxx` і `stmts.hxx` (приходить транзитивно через `lexer/lexer.hxx`).
- **Застарілий коментар:** рядок 2 у `exprs.hxx` згадує `compiler/parser/ast.hxx`.
- **Непослідовний стиль іменування:** змішано `PascalCase`, `camelCase` і нижній регістр (`Blockstmt`, `Ifstmt`, `varDeclStmt`, `expressionstmt`, `returnstmt`, `fnstmt`).
- **Невикористовуване поле:** `VariableExpr::target` ніде не читається і не записується.

---

**Пов’язані матеріали:** [Індекс фронтенду](index.md) · [Парсер](parser.md) · [Семантичний аналіз](../semantic/analyzer.md)
