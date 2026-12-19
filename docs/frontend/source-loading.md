# Source loading / Завантаження вихідних файлів

## English

`SourceLoader::load(entryFile)` is the preprocessing boundary between files and parsing. It recursively reads files, lexes each one, expands file directives into one token stream, and appends one EOF token. The parser expects directives to have been expanded already.

Implementation: `compiler/tkc_frontend/common/source/source_loader.hxx` and `.cxx`.

### Expansion behavior

- Each file path is converted to an absolute weakly canonical path before reading.
- `inc "path";` resolves a relative path against the including file's directory and recursively inserts the included file's tokens at that position. Absolute paths are used directly.
- `use tklib::name;` resolves to `name.tk` under the platform library root: `C:/TKlang/tklib/binaries` on Windows, or `$HOME/.TKlang/tklib/binaries` elsewhere.
- Standard-library imports are remembered after successful expansion, so repeated `use` directives load a module once. `inc` does not use this deduplication and may insert a file repeatedly.
- The active include stack detects cycles. Nesting is limited to 256 files.
- Directive syntax is checked for a string after `inc`, valid `tklib::name` form after `use`, and a trailing semicolon. Quoted include paths decode only escaped quotes and backslashes; empty paths fail.

The loader lexes each file before scanning directives. Directive tokens are removed; ordinary tokens are copied in order. Any file, lexing, malformed-directive, cycle, or depth error propagates as an exception. The active stack is unwound on exceptions.

### Boundary and limitations

`SourceLoader` returns tokens, not an AST. It does not parse or type-check modules. The resolver currently accepts only two-part `tklib::name` standard-library paths with `.tk` extension. There is no general include search path configuration in this implementation.

## Українською

`SourceLoader::load(entryFile)` — межа підготовки між файлами та парсером. Він рекурсивно читає файли, запускає lexer для кожного, розгортає файлові директиви в один потік токенів і додає один токен EOF. Парсер очікує, що директиви вже розгорнуті.

Реалізація: `compiler/tkc_frontend/common/getSource/source_loader.hxx` і `.cxx`.

### Як відбувається розгортання

- Перед читанням шлях перетворюється на абсолютний weakly-canonical шлях.
- `inc "path";` розв'язує відносний шлях відносно каталогу файлу, що його включає, і рекурсивно вставляє токени включеного файлу в цю позицію. Абсолютні шляхи використовуються без змін.
- `use tklib::name;` перетворюється на шлях `name.tk` у платформному каталозі бібліотеки: `C:/TKlang/tklib/binaries` у Windows або `$HOME/.TKlang/tklib/binaries` в інших системах.
- Успішно розгорнуті стандартні модулі запам'ятовуються, тому повторна директива `use` не завантажує їх знову. `inc` не має такого захисту й може включити файл кілька разів.
- Активний стек включень виявляє цикли. Глибина вкладення обмежена 256 файлами.
- Перевіряється наявність рядка після `inc`, форма `tklib::name` після `use` та крапка з комою. У лапках декодуються лише escape-послідовності для лапки й зворотної скісної риски; порожній шлях відхиляється.

Спочатку кожен файл лексично аналізується, а потім перевіряються директиви. Директиви прибираються, звичайні токени копіюються зі збереженням порядку. Помилки читання, лексера, синтаксису директив, циклу або глибини передаються як винятки. Під час винятку активний стек включень очищується.

### Межі та обмеження

`SourceLoader` повертає токени, а не AST. Він не розбирає й не перевіряє типи модулів. Розв'язувач наразі приймає лише двокомпонентний шлях стандартної бібліотеки `tklib::name` із розширенням `.tk`. Загального налаштовуваного шляху пошуку include у цій реалізації немає.
