# Парсер

**Мова:** Українська | [English](../../en/frontend/parser.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_frontend/parser/{parser.hxx, src/parser.cxx, src/memory.cxx}`  
**Ціль CMake:** `tkc_parser`

`parser` — це рекурсивно-низхідний парсер, що споживає вказівник без володіння `std::vector<token>*`, який закінчується `tokenType::eof`, і будує AST типу `program`.

## 2. Призначення та відповідальність

- Перевіряти передумови потоку токенів у конструкторі.
- Відхиляти нерозгорнуті директиви `USE`/`INC`.
- Розбирати оголошення (`fn`, змінні, виділення в купі), інструкції (`if`, `while`, `for`, `return`, блок, вираз), типи (глибина `ptr`, базовий тип, опціональний `&`) і багаторівневі вирази включно з постфіксним розіменуванням `p*`, `new T(e)` та `delete u`.
- Контролювати прогрес розбору в `mainparse()`.

## 3. Архітектура

Конструктор перевіряє три інваріанти:
1. `tokens != nullptr` (інакше `std::invalid_argument("Parser received nullptr")`).
2. `!tokens->empty()` (інакше `std::invalid_argument("Parser received empty token vector")`).
3. `tokens->back().TokenType == tokenType::eof` (інакше `std::invalid_argument("Token stream must end with EOF")`).

```mermaid
flowchart TD
    MAIN["mainparse()"] --> DECL["declaration()"]
    DECL --> DIR{"USE або INC?"}
    DIR -- Так --> THROW["throw runtime_error"]
    DIR -- Ні --> HEAP{"isHeapAllocationDeclaration() [НЕ ВИЗНАЧЕНО]"}
    HEAP -- Так --> HDECL["heapAllocationDeclaration() (memory.cxx)"]
    HEAP -- Ні --> FN{"match(FNTYPE)"}
    FN -- Так --> FDECL["functionDeclaration()"]
    FN -- Ні --> VAR{"isTypeStart() || check(Const)"}
    VAR -- Так --> VDECL["variableDeclaration()"]
    VAR -- Ні --> STMT["statement()"]
    STMT --> IF["ifStatement"]
    STMT --> WH["whileStatement"]
    STMT --> FR["forStatement"]
    STMT --> RT["returnStatement"]
    STMT --> BL["blockStatement"]
    STMT --> EX["expressionStatement"]
```

## 4. Внутрішня реалізація

### 4.1 Ланцюжок пріоритетів виразів (`src/parser.cxx`)

`expression()` → `assignment()` → `logicalOr()` → `logicalAnd()` → `equality()` → `comparison()` → `term()` → `factor()` → `unary()` → `call()` → `primary()`.

Ключові деталі:
- **`assignment()`:** розбирає `logicalOr()`, перевіряє `=`, `+=`, `-=`, `*=`, `/=`, валідує ліву частину через `isAssignmentTarget(*expr)` і право-асоціативно викликає `assignment()`.
- **`isAssignmentTarget()`:** дозволяє `VariableExpr`, `UnaryExpr` із `tokenType::MULTIPLY` або `groupingExpr`, що рекурсивно обгортає коректну ціль присвоєння.
- **`unary()`:**
  - `new T(expr)`: розбирає тип через `parseType()`, відхиляє `void` при `pointerDepth == 0` та посилання (`isref`), споживає `( expr )`, повертає `newExpr`.
  - `delete operand`: рекурсивно розбирає `unary()`, повертає `delExpr`.
  - `!`, `-`, `+`, `&`, `*`: рекурсивно розбирає `unary()`, повертає `UnaryExpr`.
- **`call()`:** у циклі обробляє виклики `( args )` та постфіксне розіменування `*` під умовою `isPostfixDereference()`.

### 4.2 Допоміжні функції пам’яті (`src/memory.cxx`)

- **`heapAllocationDeclaration()`:** розбирає `allocatedType`, відхиляє `isref` і не-вказівниковий `void`, споживає `IDENTIFIER '=' expression ';'`, **збільшує `allocatedType.pointerDepth` на 1** і повертає `varDeclStmt` із `isHeapAllocated = true`.
- **`isPostfixDereference()`:** повертає `true` тоді і лише тоді, коли `tokens[current]` — це `MULTIPLY`, а `tokens[current + 1]` належить множині `{ ;, ), }, ,, eof, =, +=, -=, *=, /=, +, -, /, ==, !=, <, >, <=, >=, &&, || }`.

### 4.3 Перевірений дефект лінкування: `isHeapAllocationDeclaration()`

`parser.hxx` оголошує `bool isHeapAllocationDeclaration() const;`, а `parser::declaration()` викликає її у `parser.cxx` (рядок 732), **але визначення відсутнє в усьому репозиторії** (ні в `parser.cxx`, ні в `memory.cxx`). Будь-який бінарник, що лінкує `tkc_parser`, отримає помилку невизначеного символу.

### 4.4 Обробка помилок і складність

- Синтаксичні помилки негайно кидають `std::runtime_error` (відновлення після помилок відсутнє).
- `mainparse()` перевіряє `if (current == start)` після кожного `declaration()`, запобігаючи нескінченному циклу.
- `forStatement()` підтримує оголошення змінної (самостійно споживає `;`), вираз (явно споживає `;`) або порожній `;`.
- **Складність:** лінійна $O(n)$ для типових інструкцій і виразів; глибина рекурсії пропорційна вкладеності.

## 5. Публічний API та інтерфейси

| Символ | Видимість | Сигнатура |
|---|---|---|
| `parser::parser` | Public | `parser(std::vector<token>* tokens)` |
| `parser::mainparse` | Public | `program mainparse()` |

Усі інші методи (`declaration`, `statement`, `expression`, `parseType`, `isTypeStart`, `isAssignmentTarget`, `heapAllocationDeclaration`, `isHeapAllocationDeclaration`, `isPostfixDereference`) є `private`.

## 6. Приклади та сценарії використання

```cpp
// Для компіляції/лінкування потрібно виправити isHeapAllocationDeclaration() і spos
SourceLoader loader;
std::vector<token> tokens = loader.load("program.tk");
parser p(&tokens);
program ast = p.mainparse();
```

`new int(42)` розбирається у `parser::unary()` (утворюючи `newExpr`), так само як `delete p` (утворюючи `delExpr`).

## 7. Обмеження

- **Невизначений метод:** `parser::isHeapAllocationDeclaration() const` не має реалізації.
- **Немає відновлення після помилок:** перша синтаксична помилка перериває розбір винятком без вказівки позиції.
- **Немає підтримки `mut`:** `tokenType::mut` ніде не перевіряється в `parseType()`, `variableDeclaration()` або `functionDeclaration()`.
- **Немає `const`-параметрів функцій** (`Const` підтримується лише у `variableDeclaration()`).
- **Неоднозначність постфіксного `*`:** ланцюжки `p**` або множення одразу після розіменування `p* * 2` не розпізнаються як постфіксне розіменування, бо `MULTIPLY` виключено з `isPostfixDereference()`.
- **Загальне повідомлення про помилку:** `consume()` завжди кидає `"unexpected token"` без очікуваного/фактичного токена.
- **Відсутній збірний заголовок** у `include/` для `parser` або `ast`.

---

**Пов’язані матеріали:** [Індекс фронтенду](index.md) · [AST](ast.md) · [Лексер](lexer.md) · [Граматика і синтаксис](../language/grammar-and-syntax.md) · [Перевірені проблеми](../development/verified-issues.md)
