Lexer Tokens
============

-- Ukrainian translation started in 539 line

TK-Language lexical token reference.

.. contents::
   :local:
   :depth: 3

Overview
--------

The lexer is the first stage of the TK-Language compiler pipeline.

Its primary responsibility is to transform source code into a sequence of
tokens that can be consumed by the parser.

Each token contains two fields:

- ``TokenType`` — the token category represented by the ``tokenType`` enum.
- ``lexeme`` — the original textual representation of the token.

The lexer is implemented in:

- ``compiler/tkc_frontend/lexer/tokens.hxx``
- ``compiler/tkc_frontend/lexer/lexer.hxx``
- ``compiler/tkc_frontend/lexer/src/lexer.cxx``

Token Structure
---------------

The token structure is defined as follows:

.. code-block:: cpp

   struct token {
       tokenType TokenType;
       std::string lexeme;
   };

The ``tokenType`` enumeration defines the available token categories.

Lexical Analysis
----------------

The main entry point of the lexer is:

.. code-block:: cpp

   std::vector<token> mainlexer(const std::string& source);

The function processes the source code and returns a vector of tokens.

The lexer performs the following operations:

1. Skips whitespace.
2. Skips single-line comments.
3. Recognizes identifiers and keywords.
4. Recognizes numeric literals.
5. Recognizes string and character literals.
6. Recognizes operators and punctuation.
7. Generates an EOF token at the end of the token stream.

Identifiers and Keywords
------------------------

Identifiers
~~~~~~~~~~~

An identifier is a user-defined name used to identify variables, functions,
and other language elements.

Identifiers must begin with an alphabetic character or an underscore.

Subsequent characters may contain:

- Alphabetic characters.
- Numeric digits.
- Underscores.

Examples:

.. code-block:: cpp

   variable
   my_function
   _internal
   value123

Keywords
~~~~~~~~

Keywords are reserved identifiers recognized by the lexer and assigned
specific token types.

.. list-table::
   :header-rows: 1
   :widths: 20 25 55

   * - Keyword
     - Token
     - Description
   * - ``int``
     - ``INTEGERTYPE``
     - Integer type.
   * - ``float``
     - ``FLOATTYPE``
     - Floating-point type.
   * - ``char``
     - ``CHARTYPE``
     - Character type.
   * - ``bool``
     - ``BOOLTYPE``
     - Boolean type.
   * - ``void``
     - ``VOIDTYPE``
     - Void type.
   * - ``fn``
     - ``FNTYPE``
     - Function declaration keyword.
   * - ``const``
     - ``Const``
     - Constant declaration modifier.
   * - ``ptr``
     - ``ptr``
     - Pointer type modifier.
   * - ``if``
     - ``IF``
     - Conditional statement.
   * - ``else``
     - ``ELSE``
     - Alternative conditional branch.
   * - ``while``
     - ``WHILE``
     - While loop.
   * - ``for``
     - ``FOR``
     - For loop.
   * - ``return``
     - ``Return``
     - Function return statement.
   * - ``new``
     - ``New``
     - Memory allocation expression.
   * - ``delete``
     - ``Delete``
     - Memory deletion expression.
   * - ``true``
     - ``TRUE``
     - Boolean true literal.
   * - ``false``
     - ``FALSE``
     - Boolean false literal.
   * - ``nullptr``
     - ``NULLPTR``
     - Null pointer literal.
   * - ``use``
     - ``USE``
     - Standard library or module import directive.
   * - ``inc``
     - ``INC``
     - Source file inclusion directive.

Literals
--------

Integer Literals
~~~~~~~~~~~~~~~~

Integer literals represent whole numeric values.

Token type: ``INTEGER_LITERAL``

Example:

.. code-block:: cpp

   0
   42
   1000

Floating-Point Literals
~~~~~~~~~~~~~~~~~~~~~~

Floating-point literals represent decimal numeric values.

Token type: ``FLOAT_LITERAL``

Example:

.. code-block:: cpp

   3.14
   0.5
   100.25

The current lexer recognizes a decimal point when it is followed by at
least one numeric digit.

String Literals
~~~~~~~~~~~~~~~

String literals represent sequences of characters enclosed in double
quotation marks.

Token type: ``STRING_LITERAL``

Example:

.. code-block:: cpp

   "Hello, world!"
   "TK-Language"
   "Text with spaces"

The lexer recognizes backslash escaping while scanning strings.

A newline inside a string literal makes the token invalid.

Character Literals
~~~~~~~~~~~~~~~~~~

Character literals represent a single character enclosed in single
quotation marks.

Token type: ``CHAR_LITERAL``

Example:

.. code-block:: cpp

   'A'
   'x'
   '\n'
   '\t'

Currently recognized escape sequences:

- ``\'``
- ``\\``
- ``\n``
- ``\t``
- ``\r``
- ``\0``

Invalid character literals are assigned the ``invalid`` token type.

Operators
---------

Assignment Operators
~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 35 45

   * - Operator
     - Token
     - Description
   * - ``=``
     - ``ASSIGN``
     - Assignment.
   * - ``+=``
     - ``PLUSASSIGN``
     - Addition assignment.
   * - ``-=``
     - ``MINUSASSIGN``
     - Subtraction assignment.
   * - ``*=``
     - ``MULTIPLYASSIGN``
     - Multiplication assignment.
   * - ``/=``
     - ``DIVIDEASSIGN``
     - Division assignment.

Arithmetic Operators
~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 35 45

   * - Operator
     - Token
     - Description
   * - ``+``
     - ``PLUS``
     - Addition.
   * - ``-``
     - ``MINUS``
     - Subtraction.
   * - ``*``
     - ``MULTIPLY``
     - Multiplication.
   * - ``/``
     - ``DIVIDE``
     - Division.

Comparison Operators
~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 35 45

   * - Operator
     - Token
     - Description
   * - ``==``
     - ``EQUAL``
     - Equality comparison.
   * - ``!=``
     - ``NOTEQUAL``
     - Inequality comparison.
   * - ``<``
     - ``LESS``
     - Less than.
   * - ``>``
     - ``GREATER``
     - Greater than.
   * - ``<=``
     - ``LESSEQUAL``
     - Less than or equal to.
   * - ``>=``
     - ``GREATEREQUAL``
     - Greater than or equal to.

Logical Operators
~~~~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 35 45

   * - Operator
     - Token
     - Description
   * - ``&&``
     - ``AND``
     - Logical AND.
   * - ``||``
     - ``OR``
     - Logical OR.
   * - ``!``
     - ``NOT``
     - Logical NOT.

Pointer and Reference Operators
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 35 45

   * - Operator
     - Token
     - Description
   * - ``&``
     - ``ref``
     - Reference-related operator.
   * - ``*``
     - ``MULTIPLY``
     - Pointer dereference or multiplication, depending on context.

The meaning of these operators is determined by the parser and subsequent
compiler stages.

Punctuation and Special Tokens
------------------------------

.. list-table::
   :header-rows: 1
   :widths: 20 35 45

   * - Symbol
     - Token
     - Description
   * - ``;``
     - ``semicolon``
     - Statement terminator.
   * - ``(``
     - ``leftparen``
     - Opening parenthesis.
   * - ``)``
     - ``rightparen``
     - Closing parenthesis.
   * - ``{``
     - ``leftbrace``
     - Opening brace.
   * - ``}``
     - ``rightbrace``
     - Closing brace.
   * - ``,``
     - ``comma``
     - Argument or parameter separator.
   * - ``::``
     - ``scope``
     - Scope resolution operator.

End of File
~~~~~~~~~~~

Token type: ``eof``

The lexer automatically appends an EOF token after processing the entire
source code.

Its lexeme is an empty string.

The parser uses this token to determine when the token stream has ended.

Invalid Tokens
~~~~~~~~~~~~~~

Token type: ``invalid``

This token represents an invalid or unsupported lexical sequence.

Examples include:

- Unsupported single-character operators.
- Invalid character literals.
- Unterminated string literals.
- Malformed scope operators.

Whitespace and Comments
-----------------------

Whitespace
~~~~~~~~~~

The lexer ignores whitespace characters using ``std::isspace``.

This includes spaces, tabs, and newline characters.

Whitespace does not generate tokens.

Comments
~~~~~~~~

The current lexer supports single-line comments beginning with ``//``.

Example:

.. code-block:: cpp

   // This is a comment
   int value = 10;

Comments are skipped and do not generate tokens.

Lexer Internal Functions
------------------------

The lexer provides several internal functions responsible for processing
different source code elements.

.. list-table::
   :header-rows: 1
   :widths: 30 70

   * - Function
     - Responsibility
   * - ``advance()``
     - Consumes the current character and updates the source position.
   * - ``peek()``
     - Reads the current character without advancing.
   * - ``match()``
     - Checks and consumes an expected character.
   * - ``skipWhitespace()``
     - Skips whitespace characters.
   * - ``skipcomment()``
     - Skips a single-line comment.
   * - ``readIdentifier()``
     - Reads identifiers and recognizes keywords.
   * - ``readNumber()``
     - Reads integer and floating-point literals.
   * - ``readOperator()``
     - Recognizes operators and punctuation.
   * - ``readstr()``
     - Reads string literals.
   * - ``readchar()``
     - Reads character literals.
   * - ``addToken()``
     - Appends a token to the token vector.

Public Interface
----------------

The lexer exposes two public functions.

``mainlexer()``
~~~~~~~~~~~~~~~

.. code-block:: cpp

   std::vector<token> mainlexer(
       const std::string& source
   );

Processes a source string and returns its token sequence.

``getFileLexer()``
~~~~~~~~~~~~~~~~~~

.. code-block:: cpp

   std::vector<token> getFileLexer(
       const std::string& path
   );

Reads a source file using the project's file subsystem and passes its
contents to ``mainlexer()``.

Implementation Notes
--------------------

The following details describe the current implementation rather than
guaranteeing permanent language specification rules.

- The lexer currently recognizes decimal floating-point literals without
  exponent notation.
- String scanning recognizes backslash escaping but does not validate
  individual escape sequences.
- Character literals use an explicitly defined set of escape sequences.
- Source line and column counters are maintained internally.
- Token objects currently store only the token type and lexeme.
- The lexer does not currently generate separate tokens for whitespace
  or comments.
- Identifiers are case-sensitive.

Some token types declared in ``tokenType`` may not yet be generated by
the current lexer implementation.

---

Документація токенів
====================

Довідник лексичних токенів TK-Language.

.. contents::
   :local:
   :depth: 3

Огляд
-----

Лексер є першим етапом конвеєра компіляції TK-Language.

Його основне завдання — перетворення вихідного коду на послідовність
токенів, яку надалі використовує парсер.

Кожен токен містить два поля:

- ``TokenType`` — категорія токена, представлена переліком ``tokenType``.
- ``lexeme`` — початкове текстове представлення токена.

Реалізація лексера розташована у файлах:

- ``compiler/lexer/lexer.hxx``
- ``compiler/lexer/lexer.cxx``

Структура токена
----------------

Структура токена визначена таким чином:

.. code-block:: cpp

   struct token {
       tokenType TokenType;
       std::string lexeme;
   };

Перелік ``tokenType`` визначає доступні категорії токенів.

Лексичний аналіз
----------------

Основна точка входу лексера:

.. code-block:: cpp

   std::vector<token> mainlexer(const std::string& source);

Функція обробляє вихідний код і повертає вектор токенів.

Лексер виконує такі операції:

1. Пропускає пробільні символи.
2. Пропускає однорядкові коментарі.
3. Розпізнає ідентифікатори та ключові слова.
4. Розпізнає числові літерали.
5. Розпізнає рядкові та символьні літерали.
6. Розпізнає оператори та пунктуацію.
7. Додає токен EOF наприкінці послідовності.

Ідентифікатори та ключові слова
-------------------------------

Ідентифікатори
~~~~~~~~~~~~~~

Ідентифікатор — це ім'я, яке користувач визначає для позначення змінних,
функцій та інших елементів мови.

Ідентифікатор повинен починатися з літери або символу підкреслення.

Наступні символи можуть містити:

- Літери.
- Числові цифри.
- Символи підкреслення.

Приклади:

.. code-block:: cpp

   variable
   my_function
   _internal
   value123

Ключові слова
~~~~~~~~~~~~~

Ключові слова — це зарезервовані ідентифікатори, які лексер розпізнає
та призначає їм спеціальні типи токенів.

.. list-table::
   :header-rows: 1
   :widths: 20 25 55

   * - Ключове слово
     - Токен
     - Опис
   * - ``int``
     - ``INTEGERTYPE``
     - Цілочисельний тип.
   * - ``float``
     - ``FLOATTYPE``
     - Тип чисел із рухомою комою.
   * - ``char``
     - ``CHARTYPE``
     - Символьний тип.
   * - ``bool``
     - ``BOOLTYPE``
     - Логічний тип.
   * - ``void``
     - ``VOIDTYPE``
     - Тип відсутності значення.
   * - ``fn``
     - ``FNTYPE``
     - Ключове слово оголошення функції.
   * - ``const``
     - ``Const``
     - Модифікатор константного оголошення.
   * - ``ptr``
     - ``ptr``
     - Модифікатор типу вказівника.
   * - ``if``
     - ``IF``
     - Умовний оператор.
   * - ``else``
     - ``ELSE``
     - Альтернативна гілка умовного оператора.
   * - ``while``
     - ``WHILE``
     - Цикл while.
   * - ``for``
     - ``FOR``
     - Цикл for.
   * - ``return``
     - ``Return``
     - Повернення значення з функції.
   * - ``new``
     - ``New``
     - Вираз виділення пам'яті.
   * - ``delete``
     - ``Delete``
     - Видалення об'єкта.
   * - ``true``
     - ``TRUE``
     - Логічне значення true.
   * - ``false``
     - ``FALSE``
     - Логічне значення false.
   * - ``nullptr``
     - ``NULLPTR``
     - Літерал нульового вказівника.
   * - ``use``
     - ``USE``
     - Директива підключення бібліотеки або модуля.
   * - ``inc``
     - ``INC``
     - Директива включення вихідного файлу.

Літерали
--------

Цілочисельні літерали
~~~~~~~~~~~~~~~~~~~~~

Цілочисельні літерали представляють цілі числові значення.

Тип токена: ``INTEGER_LITERAL``

Приклади:

.. code-block:: cpp

   0
   42
   1000

Літерали з рухомою комою
~~~~~~~~~~~~~~~~~~~~~~~~

Літерали з рухомою комою представляють десяткові числові значення.

Тип токена: ``FLOAT_LITERAL``

Приклади:

.. code-block:: cpp

   3.14
   0.5
   100.25

Поточний лексер розпізнає десяткову крапку, якщо після неї знаходиться
щонайменше одна числова цифра.

Рядкові літерали
~~~~~~~~~~~~~~~~

Рядкові літерали представляють послідовності символів, обмежені
подвійними лапками.

Тип токена: ``STRING_LITERAL``

Приклади:

.. code-block:: cpp

   "Hello, world!"
   "TK-Language"
   "Text with spaces"

Під час обробки рядків лексер враховує екранування символів за допомогою
зворотної скісної риски.

Символ нового рядка всередині рядкового літерала призводить до створення
некоректного токена.

Символьні літерали
~~~~~~~~~~~~~~~~~~

Символьні літерали представляють один символ, обмежений одинарними
лапками.

Тип токена: ``CHAR_LITERAL``

Приклади:

.. code-block:: cpp

   'A'
   'x'
   '\n'
   '\t'

Поточна реалізація підтримує такі escape-послідовності:

- ``\'``
- ``\\``
- ``\n``
- ``\t``
- ``\r``
- ``\0``

Некоректні символьні літерали отримують тип токена ``invalid``.

Оператори
---------

Оператори присвоєння
~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 35 45

   * - Оператор
     - Токен
     - Опис
   * - ``=``
     - ``ASSIGN``
     - Присвоєння.
   * - ``+=``
     - ``PLUSASSIGN``
     - Присвоєння з додаванням.
   * - ``-=``
     - ``MINUSASSIGN``
     - Присвоєння з відніманням.
   * - ``*=``
     - ``MULTIPLYASSIGN``
     - Присвоєння з множенням.
   * - ``/=``
     - ``DIVIDEASSIGN``
     - Присвоєння з діленням.

Арифметичні оператори
~~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 35 45

   * - Оператор
     - Токен
     - Опис
   * - ``+``
     - ``PLUS``
     - Додавання.
   * - ``-``
     - ``MINUS``
     - Віднімання.
   * - ``*``
     - ``MULTIPLY``
     - Множення.
   * - ``/``
     - ``DIVIDE``
     - Ділення.

Оператори порівняння
~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 35 45

   * - Оператор
     - Токен
     - Опис
   * - ``==``
     - ``EQUAL``
     - Перевірка рівності.
   * - ``!=``
     - ``NOTEQUAL``
     - Перевірка нерівності.
   * - ``<``
     - ``LESS``
     - Менше.
   * - ``>``
     - ``GREATER``
     - Більше.
   * - ``<=``
     - ``LESSEQUAL``
     - Менше або дорівнює.
   * - ``>=``
     - ``GREATEREQUAL``
     - Більше або дорівнює.

Логічні оператори
~~~~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 35 45

   * - Оператор
     - Токен
     - Опис
   * - ``&&``
     - ``AND``
     - Логічне І.
   * - ``||``
     - ``OR``
     - Логічне АБО.
   * - ``!``
     - ``NOT``
     - Логічне НЕ.

Оператори вказівників і посилань
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 35 45

   * - Оператор
     - Токен
     - Опис
   * - ``&``
     - ``ref``
     - Оператор, пов'язаний із посиланнями.
   * - ``*``
     - ``MULTIPLY``
     - Розіменування вказівника або множення залежно від контексту.

Значення цих операторів визначається парсером та наступними етапами
компіляції.

Пунктуація та спеціальні токени
-------------------------------

.. list-table::
   :header-rows: 1
   :widths: 20 35 45

   * - Символ
     - Токен
     - Опис
   * - ``;``
     - ``semicolon``
     - Завершення інструкції.
   * - ``(``
     - ``leftparen``
     - Відкривальна кругла дужка.
   * - ``)``
     - ``rightparen``
     - Закривальна кругла дужка.
   * - ``{``
     - ``leftbrace``
     - Відкривальна фігурна дужка.
   * - ``}``
     - ``rightbrace``
     - Закривальна фігурна дужка.
   * - ``,``
     - ``comma``
     - Роздільник аргументів або параметрів.
   * - ``::``
     - ``scope``
     - Оператор розділення областей видимості.

Кінець файлу
~~~~~~~~~~~~

Тип токена: ``eof``

Після обробки всього вихідного коду лексер автоматично додає токен EOF.

Його лексема є порожнім рядком.

Парсер використовує цей токен для визначення завершення послідовності
токенів.

Некоректні токени
~~~~~~~~~~~~~~~~~

Тип токена: ``invalid``

Цей токен представляє некоректну або непідтримувану лексичну
послідовність.

Приклади:

- Непідтримувані односимвольні оператори.
- Некоректні символьні літерали.
- Незакриті рядкові літерали.
- Некоректні оператори області видимості.

Пробільні символи та коментарі
------------------------------

Пробільні символи
~~~~~~~~~~~~~~~~~

Лексер ігнорує пробільні символи за допомогою ``std::isspace``.

До них належать пробіли, табуляції та символи нового рядка.

Пробільні символи не створюють окремих токенів.

Коментарі
~~~~~~~~~

Поточний лексер підтримує однорядкові коментарі, які починаються з ``//``.

Приклад:

.. code-block:: cpp

   // This is a comment
   int value = 10;

Коментарі пропускаються та не створюють токенів.

Внутрішні функції лексера
-------------------------

Лексер має декілька внутрішніх функцій, кожна з яких відповідає за
обробку певних елементів вихідного коду.

.. list-table::
   :header-rows: 1
   :widths: 30 70

   * - Функція
     - Призначення
   * - ``advance()``
     - Споживає поточний символ та оновлює позицію у вихідному коді.
   * - ``peek()``
     - Читає поточний символ без переміщення позиції.
   * - ``match()``
     - Перевіряє та споживає очікуваний символ.
   * - ``skipWhitespace()``
     - Пропускає пробільні символи.
   * - ``skipcomment()``
     - Пропускає однорядковий коментар.
   * - ``readIdentifier()``
     - Зчитує ідентифікатори та розпізнає ключові слова.
   * - ``readNumber()``
     - Зчитує цілочисельні та десяткові літерали.
   * - ``readOperator()``
     - Розпізнає оператори та пунктуацію.
   * - ``readstr()``
     - Зчитує рядкові літерали.
   * - ``readchar()``
     - Зчитує символьні літерали.
   * - ``addToken()``
     - Додає токен до вектора токенів.

Публічний інтерфейс
-------------------

Лексер надає дві публічні функції.

``mainlexer()``
~~~~~~~~~~~~~~~

.. code-block:: cpp

   std::vector<token> mainlexer(
       const std::string& source
   );

Обробляє рядок вихідного коду та повертає послідовність токенів.

``getFileLexer()``
~~~~~~~~~~~~~~~~~~

.. code-block:: cpp

   std::vector<token> getFileLexer(
       const std::string& path
   );

Читає вихідний файл за допомогою файлової підсистеми проєкту та передає
його вміст у ``mainlexer()``.

Примітки щодо реалізації
-----------------------

Наведені нижче деталі описують поточну реалізацію, а не гарантують
незмінність специфікації мови в майбутньому.

- Лексер розпізнає десяткові числа без експоненційного запису.
- Під час зчитування рядків враховується екранування символів, але
  окремі escape-послідовності не перевіряються.
- Символьні літерали використовують явно визначений набір
  escape-послідовностей.
- Лексер внутрішньо відстежує номери рядків і стовпців.
- Структура токена наразі зберігає лише тип токена та його лексему.
- Лексер не створює окремих токенів для пробілів або коментарів.
- Ідентифікатори є чутливими до регістру.

Деякі типи токенів, оголошені в ``tokenType``, можуть поки не
генеруватися поточною реалізацією лексера.
