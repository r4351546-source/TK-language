# Лексер

**Мова:** Українська | [English](../../en/frontend/lexer.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_frontend/lexer/`  
**Ціль CMake:** `tkc_lexer`  
**Збірний заголовок:** `include/lexer.hxx`

Лексер виконує однопрохідне посимвольне сканування `std::string` і повертає `std::vector<token>`, який завершується токеном `tokenType::eof`.

## 2. Призначення та відповідальність

- Класифікувати ключові слова, ідентифікатори, цілі та дробові літерали, рядкові й символьні літерали, оператори та пунктуацію.
- Пропускати пробільні символи ASCII та однорядкові коментарі `//`.
- Повертати токени `tokenType::invalid` для нерозпізнаних символів або некоректних літералів замість кидання винятків.

## 3. Архітектура

Реалізацію розділено на три одиниці трансляції:

| Файл | Відповідальність |
|---|---|
| `tokens.hxx` | Визначає `enum class tokenType` (54 елементи) |
| `lexer.hxx` | Визначає `struct token` і `class lexer` |
| `src/lexer.cxx` | Головний цикл (`mainlexer`, `getFileLexer`), допоміжні методи курсора (`advance`, `peek`, `match`), пробіли/коментарі, `readNumber`, `readstr`, `readchar` |
| `src/read_identifiers.cxx` | `readIdentifier()` і ланцюжок перевірки ключових слів (21 слово) |
| `src/read_operators.cxx` | `readOperator(char)` для одно- та двосимвольних операторів і пунктуації |

```mermaid
flowchart TD
    START["mainlexer(source)"] --> LOOP{"current < src.size()"}
    LOOP -- "//" --> CMT["skipcomment()"] --> LOOP
    LOOP -- "isspace" --> WS["advance() + skipWhitespace()"] --> LOOP
    LOOP -- "isalpha або '_'" --> ID["readIdentifier()"] --> ADD["addToken()"] --> LOOP
    LOOP -- "isdigit" --> NUM["readNumber()"] --> ADD
    LOOP -- "'\"'" --> STR["readstr()"] --> ADD
    LOOP -- "'\\''" --> CHR["readchar()"] --> ADD
    LOOP -- Інше --> OP["readOperator()"] --> ADD
    LOOP -- Кінець --> EOF["addToken(eof, \"\")"]
```

## 4. Внутрішня реалізація

### 4.1 Відображення ключових слів (`read_identifiers.cxx`)

Ідентифікатори починаються з `std::isalpha(...) || peek() == '_'` і продовжуються символами `std::isalnum(...) || peek() == '_'`.

| Лексема | `tokenType` | Лексема | `tokenType` | Лексема | `tokenType` |
|---|---|---|---|---|---|
| `if` | `IF` | `int` | `INTEGERTYPE` | `false` | `FALSE` |
| `for` | `FOR` | `const` | `Const` | `use` | `USE` |
| `else` | `ELSE` | `char` | `CHARTYPE` | `inc` | `INC` |
| `nullptr` | `NULLPTR` | `float` | `FLOATTYPE` | `ptr` | `ptr` |
| `while` | `WHILE` | `return` | `Return` | `new` | `New` |
| `bool` | `BOOLTYPE` | `fn` | `FNTYPE` | `delete` | `Delete` |
| `void` | `VOIDTYPE` | `true` | `TRUE` | `mut` | `mut` |

Будь-який інший ідентифікатор отримує `tokenType::IDENTIFIER`. Ключове слово `mut` токенізується, але не обробляється у `parser` або `semantic`.

### 4.2 Числові літерали (`readNumber`)

- Зчитує одну або більше ASCII-цифр.
- Читає дробову частину **лише** якщо за `.` одразу йде ASCII-цифра (`isdigit(src[current + 1])`), повертаючи `FLOAT_LITERAL`; інакше повертає `INTEGER_LITERAL`, а крапка на наступній ітерації стає `tokenType::invalid`.
- Шістнадцяткові, двійкові, вісімкові формати, суфікси (`f`/`u`) та експоненційний запис (`1e5`) не підтримуються.

### 4.3 Рядкові літерали (`readstr`)

- Споживає відкриваючі `"`.
- Повертає `tokenType::invalid` на `\n` або EOF до закриваючих `"`.
- Обробляє `\` через прапорець `escaped`, щоб наступний символ не завершував рядок (дозволяє `\"` і `\\`). Лексер не перевіряє допустимість escape-послідовностей; декодування виконують споживачі (наприклад, `SourceLoader::decodeStringLiteral`).
- Повернута лексема містить лапки.

### 4.4 Символьні літерали (`readchar`)

- Споживає відкриваючі `'`.
- Встановлює `valid = false`, якщо досягнуто EOF, `\n` або одразу `'` (порожній `''`).
- Після `\` дозволяє лише `\n`, `\t`, `\r`, `\0`, `\'` або `\\`; решта встановлює `valid = false`.
- Закриває літерал через `match('\'')`. Якщо її немає, споживає символи до `\n`, `'` або EOF (разом із кінцевим `'`, якщо знайдено) і повертає `invalid`.
- Повертає `CHAR_LITERAL` при `valid == true`, інакше `invalid`.

### 4.5 Оператори та пунктуація (`read_operators.cxx`)

| Вхід | Токен | Вхід | Токен |
|---|---|---|---|
| `=` / `==` | `ASSIGN` / `EQUAL` | `<` / `<=` | `LESS` / `LESSEQUAL` |
| `+` / `+=` | `PLUS` / `PLUSASSIGN` | `>` / `>=` | `GREATER` / `GREATEREQUAL` |
| `-` / `-=` | `MINUS` / `MINUSASSIGN` | `&&` / `&` | `AND` / `ref` |
| `*` / `*=` | `MULTIPLY` / `MULTIPLYASSIGN` | `\|\|` / `\|` | `OR` / `invalid` |
| `/` / `/=` | `DIVIDE` / `DIVIDEASSIGN` | `::` / `:` | `scope` / `invalid` |
| `!` / `!=` | `NOT` / `NOTEQUAL` | `;` `,` `(` `)` `{` `}` | `semicolon`, `comma`, `leftparen`, `rightparen`, `leftbrace`, `rightbrace` |

Усі інші одиночні символи повертають `tokenType::invalid`.

### 4.6 Повторне використання і складність

- `mainlexer()` скидає `src`, `tokens`, `current = 0`, `start = 0`, `spos.setColumn(1)` і `spos.setLine(1)`, тому один екземпляр `lexer` можна використовувати повторно.
- **Складність:** $O(n)$ часу за довжиною входу $n$ (один прохід із переглядом уперед не більше ніж на 1 байт); $O(n)$ пам’яті на копію `src` та лексеми.

## 5. Публічний API та інтерфейси

| Символ | Файл | Опис |
|---|---|---|
| `enum class tokenType` | `tokens.hxx` | Перелік типів токенів (змішаний стиль іменування: `IF`, `Const`, `Return`, `New`, `Delete`, `ptr`, `mut`, `ref`, `semicolon`, `eof`) |
| `struct token` | `lexer.hxx` | `{ tokenType TokenType; std::string lexeme; }` |
| `lexer::mainlexer(const std::string&)` | `lexer.hxx` | Сканує рядок у вектор токенів із кінцевим `tokenType::eof` |
| `lexer::getFileLexer(const std::string&)` | `lexer.hxx` | Читає файл через `file::readFile` і викликає `mainlexer` |

## 6. Приклади та сценарії використання

```cpp
lexer scanner;
auto tokens = scanner.mainlexer("fn int main() { return 0; }");
// Результат: FNTYPE, INTEGERTYPE, IDENTIFIER("main"), leftparen, rightparen,
//            leftbrace, Return, INTEGER_LITERAL("0"), semicolon, rightbrace, eof
```

Повний набір із 14 перевірок (ключові слова, ідентифікатори, числа, оператори, рядки, символи, коментарі, невалідні символи, порожній вхід і повторне використання лексера) міститься у `tests/test_lexer.cxx`.

## 7. Обмеження

- **Залежність від дефектного глобального `spos`:** `advance()` та `mainlexer()` звертаються до `spos` із `common/sourcepos.hxx`.
- **Немає блокових коментарів (`/* ... */`).**
- **Немає ключового слова типу `string`, операторів `%`, `++`/`--`, побітових операторів, дужок `[]` і крапки `.`.**
- **Немає позицій у `token`:** інформація про рядок і колонку втрачається після сканування.
- **Зайвий `advance()` перед `skipWhitespace()`** у `mainlexer()` (нешкідливо, бо символ уже перевірено як пробільний).
- **Немає валідації escape-послідовностей у `readstr()`** (наприклад, `"\q"` приймається як `STRING_LITERAL`).

---

**Пов’язані матеріали:** [Індекс фронтенду](index.md) · [SourceLoader](source-loader.md) · [Парсер](parser.md) · [Граматика і синтаксис](../language/grammar-and-syntax.md) · [Тестування](../development/testing.md)
