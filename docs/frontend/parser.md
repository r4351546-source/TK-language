# Parser / Парсер

## English

The `parser` consumes a pointer to a token vector and builds a `program` AST using recursive descent. Construction rejects a null vector, an empty vector, or a stream whose last token is not EOF. `mainparse()` resets the cursor, parses declarations until EOF, and guards against a parser routine that makes no progress.

Implementation: `compiler/tkc_frontend/parser/parser.hxx` and `compiler/tkc_frontend/parser/src/parser.cxx`; AST node definitions are in `compiler/tkc_frontend/ast/`.

### Top-level declarations and statements

`declaration()` rejects unexpanded `use`/`inc` directives, recognizes heap-allocation declarations, function declarations prefixed with `fn`, and variable declarations (including `const`), then falls back to statements. Functions parse a return type, name, typed parameters, and a braced body. Variable declarations parse a type, name, optional `= expression`, and semicolon. Blocks repeatedly parse declarations until `}`.

Statement dispatch recognizes `if`, `while`, `for`, `return`, and blocks; other statements are parsed as expression statements ending in `;`. `for` stores optional initializer, condition, increment, and body in one `forStmt` node. Parsing syntax does not decide whether condition types or return rules are valid; semantic analysis does that later.

### Expression precedence

The recursive-descent levels, from low to high, are:

```text
assignment (right-associative)
logical OR
logical AND
equality
comparison
addition / subtraction
multiplication / division
unary: new, delete, !, +, -, &, *
call and postfix dereference
primary: literals, identifiers, parenthesized expressions
```

Binary levels build left-associated `BinaryExpr` trees. Assignment recurses on its right side and only accepts a variable, dereference, or grouped assignment target. Calls parse comma-separated arguments. `new` parses a type and parenthesized initializer; `delete` parses a unary operand.

### Errors and limitations

`consume()` reports an unexpected token with a runtime exception; other malformed constructs also throw rather than returning a partial-recovery AST. `SourceLoader::load()` must run first because parser rejects remaining file directives. Type grammar accepts pointer prefixes, base tokens `int`/`float`/`char`/`bool`/`void`, and an optional reference suffix.

## Українською

`parser` приймає вказівник на вектор токенів і будує AST типу `program` методом рекурсивного спуску. Конструктор відхиляє нульовий вказівник, порожній вектор або потік, останній токен якого не EOF. `mainparse()` скидає позицію, розбирає оголошення до EOF і перевіряє, що парсер просувається по токенах.

Реалізація: `compiler/tkc_frontend/parser/parser.hxx` і `.cxx`; вузли AST визначено в `compiler/tkc_frontend/ast/`.

### Оголошення та інструкції

`declaration()` відхиляє нерозгорнуті `use`/`inc`, розпізнає heap-оголошення, функції з префіксом `fn` і змінні (зокрема `const`), а далі передає обробку інструкціям. Функція містить тип повернення, ім'я, типізовані параметри й тіло в дужках. Оголошення змінної містить тип, ім'я, необов'язковий `= expression` і крапку з комою. Блок розбирає оголошення до `}`.

Диспетчер інструкцій розпізнає `if`, `while`, `for`, `return` і блок; інші конструкції розбираються як вирази з `;`. `for` зберігає необов'язкові ініціалізатор, умову, крок і тіло в одному вузлі `forStmt`. Парсер не визначає семантичну коректність типу умови чи повернення — це перевіряється пізніше.

### Пріоритет операторів

Рівні рекурсивного спуску від найнижчого пріоритету до найвищого:

```text
присвоєння (правоасоціативне)
логічне OR
логічне AND
рівність
порівняння
додавання / віднімання
множення / ділення
унарні: new, delete, !, +, -, &, *
виклик і постфіксне розіменування
первинні: літерали, ідентифікатори, дужки
```

Бінарні рівні будують лівоасоціативні дерева `BinaryExpr`. Присвоєння рекурсивно розбирає праву частину й дозволяє як ціль змінну, розіменування або такий вираз у дужках. Виклик розбирає аргументи через кому. `new` розбирає тип і ініціалізатор у дужках; `delete` — унарний операнд.

### Помилки та межі

`consume()` повідомляє про неочікуваний токен через runtime exception; інші помилкові конструкції також кидають винятки замість побудови часткового AST із відновленням. Перед парсером має виконатися `SourceLoader::load()`, бо парсер відхиляє файлові директиви. Граматика типу приймає префікси вказівника, базові токени `int`/`float`/`char`/`bool`/`void` і необов'язковий суфікс посилання.
