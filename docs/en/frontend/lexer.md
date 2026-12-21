# Lexer

**Language:** English | [Українська](../../uk/frontend/lexer.md)

---

## 1. Introduction

**Location:** `compiler/tkc_frontend/lexer/`  
**CMake target:** `tkc_lexer`  
**Umbrella header:** `include/lexer.hxx`

The lexer performs single-pass character scanning over a `std::string` and produces a `std::vector<token>` ending with `tokenType::eof`.

## 2. Purpose and Responsibilities

- Classify keywords, identifiers, integer/float literals, string/character literals, operators, and punctuation.
- Skip ASCII whitespace and `//` single-line comments.
- Emit `tokenType::invalid` tokens for unrecognized characters or malformed literals rather than throwing exceptions.

## 3. Architecture

Implementation is split across three translation units:

| File | Responsibility |
|---|---|
| `tokens.hxx` | Defines `enum class tokenType` (54 enumerators) |
| `lexer.hxx` | Defines `struct token` and `class lexer` |
| `src/lexer.cxx` | Main loop (`mainlexer`, `getFileLexer`), cursor helpers (`advance`, `peek`, `match`), whitespace/comments, `readNumber`, `readstr`, `readchar` |
| `src/read_identifiers.cxx` | `readIdentifier()` and keyword dispatch chain (21 keywords) |
| `src/read_operators.cxx` | `readOperator(char)` covering 1- and 2-character operators and punctuation |

```mermaid
flowchart TD
    START["mainlexer(source)"] --> LOOP{"current < src.size()"}
    LOOP -- "//" --> CMT["skipcomment()"] --> LOOP
    LOOP -- "isspace" --> WS["advance() + skipWhitespace()"] --> LOOP
    LOOP -- "isalpha or '_'" --> ID["readIdentifier()"] --> ADD["addToken()"] --> LOOP
    LOOP -- "isdigit" --> NUM["readNumber()"] --> ADD
    LOOP -- "'\"'" --> STR["readstr()"] --> ADD
    LOOP -- "'\\''" --> CHR["readchar()"] --> ADD
    LOOP -- Other --> OP["readOperator()"] --> ADD
    LOOP -- End --> EOF["addToken(eof, \"\")"]
```

## 4. Internal Implementation

### 4.1 Keyword Mapping (`read_identifiers.cxx`)

Identifier characters satisfy `std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_'`, starting with `std::isalpha(...) || peek() == '_'`.

| Lexeme | `tokenType` | Lexeme | `tokenType` | Lexeme | `tokenType` |
|---|---|---|---|---|---|
| `if` | `IF` | `int` | `INTEGERTYPE` | `false` | `FALSE` |
| `for` | `FOR` | `const` | `Const` | `use` | `USE` |
| `else` | `ELSE` | `char` | `CHARTYPE` | `inc` | `INC` |
| `nullptr` | `NULLPTR` | `float` | `FLOATTYPE` | `ptr` | `ptr` |
| `while` | `WHILE` | `return` | `Return` | `new` | `New` |
| `bool` | `BOOLTYPE` | `fn` | `FNTYPE` | `delete` | `Delete` |
| `void` | `VOIDTYPE` | `true` | `TRUE` | `mut` | `mut` |

Any other identifier yields `tokenType::IDENTIFIER`. Note that `mut` is tokenized here but is not handled by `parser` or `semantic`.

### 4.2 Numeric Literals (`readNumber`)

- Reads one or more ASCII digits.
- Consumes a fractional part **only** when `.` is immediately followed by an ASCII digit (`isdigit(src[current + 1])`), emitting `FLOAT_LITERAL`; otherwise emits `INTEGER_LITERAL` and leaves `.` for the next iteration (where `readOperator` emits `invalid`).
- No hexadecimal, binary, octal, suffix (`f`/`u`), or scientific notation (`1e5`) is supported.

### 4.3 String Literals (`readstr`)

- Consumes opening `"`.
- Stops with `tokenType::invalid` on `\n` or EOF before closing `"`.
- Handles `\` by toggling an `escaped` flag so the immediately following character is skipped (allowing `\"` and `\\` without closing early). Any escaped character is accepted lexically; decoding is deferred to consumers such as `SourceLoader::decodeStringLiteral`.
- Returned lexeme includes surrounding quotes.

### 4.4 Character Literals (`readchar`)

- Consumes opening `'`.
- Marks `valid = false` if at EOF, `\n`, or immediate `'` (empty `''`).
- If the character is `\`, accepts only `\n`, `\t`, `\r`, `\0`, `\'`, or `\\`; other escape letters set `valid = false`.
- Calls `match('\'')` for closing quote. If missing, marks `valid = false` and consumes characters until `\n`, `'`, or EOF (consuming a trailing `'` if found).
- Emits `CHAR_LITERAL` when `valid`, else `invalid`.

### 4.5 Operators and Punctuation (`read_operators.cxx`)

| Input | Token | Input | Token |
|---|---|---|---|
| `=` / `==` | `ASSIGN` / `EQUAL` | `<` / `<=` | `LESS` / `LESSEQUAL` |
| `+` / `+=` | `PLUS` / `PLUSASSIGN` | `>` / `>=` | `GREATER` / `GREATEREQUAL` |
| `-` / `-=` | `MINUS` / `MINUSASSIGN` | `&&` / `&` | `AND` / `ref` |
| `*` / `*=` | `MULTIPLY` / `MULTIPLYASSIGN` | `\|\|` / `\|` | `OR` / `invalid` |
| `/` / `/=` | `DIVIDE` / `DIVIDEASSIGN` | `::` / `:` | `scope` / `invalid` |
| `!` / `!=` | `NOT` / `NOTEQUAL` | `;` `,` `(` `)` `{` `}` | `semicolon`, `comma`, `leftparen`, `rightparen`, `leftbrace`, `rightbrace` |

All other single characters return `tokenType::invalid`.

### 4.6 Reuse and Complexity

- `mainlexer()` resets `src`, `tokens`, `current = 0`, `start = 0`, `spos.setColumn(1)`, and `spos.setLine(1)`, so a single `lexer` instance is reusable across calls.
- **Complexity:** $O(n)$ time in input length $n$ (single pass, constant-length lookahead of at most 1 byte); $O(n)$ space for stored lexemes and `src` copy.

## 5. Public API and Interfaces

| Symbol | File | Description |
|---|---|---|
| `enum class tokenType` | `tokens.hxx` | Token kind enum (note mixed naming: `IF`, `Const`, `Return`, `New`, `Delete`, `ptr`, `mut`, `ref`, `semicolon`, `eof`) |
| `struct token` | `lexer.hxx` | `{ tokenType TokenType; std::string lexeme; }` |
| `lexer::mainlexer(const std::string&)` | `lexer.hxx` | Scans string into token vector terminated by `tokenType::eof` |
| `lexer::getFileLexer(const std::string&)` | `lexer.hxx` | Reads file via `file::readFile` then calls `mainlexer` |

## 6. Examples and Usage Scenarios

```cpp
lexer scanner;
auto tokens = scanner.mainlexer("fn int main() { return 0; }");
// Produces: FNTYPE, INTEGERTYPE, IDENTIFIER("main"), leftparen, rightparen,
//           leftbrace, Return, INTEGER_LITERAL("0"), semicolon, rightbrace, eof
```

See `tests/test_lexer.cxx` for the full set of 14 test cases covering keywords, identifiers, numbers, operators, strings, chars, comments, invalid tokens, empty input, and lexer reuse.

## 7. Limitations

- **Depends on broken global `spos`:** `advance()` and `mainlexer()` mutate `spos` from `common/sourcepos.hxx`.
- **No block comments (`/* ... */`).**
- **No `string` type keyword, no `%`, no `++`/`--`, no bitwise operators, no brackets `[]` or dot `.`.**
- **No position stored on `token`:** Line/column information is lost after scanning.
- **Extra redundant `advance()` before `skipWhitespace()`** in `mainlexer()` (harmless since the character is already verified whitespace).
- **No escape validation inside `readstr()`** (e.g., `"\q"` is accepted as `STRING_LITERAL`).

---

**Related:** [Frontend Index](index.md) · [SourceLoader](source-loader.md) · [Parser](parser.md) · [Grammar and Syntax](../language/grammar-and-syntax.md) · [Testing](../development/testing.md)
