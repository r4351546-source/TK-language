# Спільна інфраструктура та SourceLocation

**Мова:** Українська | [English](../../en/frontend/common-and-source-location.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_frontend/common/`

Каталог `common` надає читання файлів (`file`), спільне відстеження позиції в сирцевому файлі (`SourceLocation`) та містить `SourceLoader` (описано окремо в [SourceLoader](source-loader.md)).

## 2. Призначення та відповідальність

- **`file`** перевіряє розширення файлу (`.tk` або `.tkl`), відкриває файл у бінарному режимі, зчитує весь його вміст у `std::string` та записує шлях у `spos`.
- **`SourceLocation`** моделює курсор `(filename, line, column)`, задуманий як синглтон для `file`, `lexer` та `tkc_diagnostics`.

## 3. Архітектура

- `file` залежить від `common/sourcepos.hxx`.
- `lexer` залежить від `file/file.hxx` і `common/sourcepos.hxx`.
- `tkc_diagnostics` залежить від `common/sourcepos.hxx`.

## 4. Внутрішня реалізація

### 4.1 `file::readFile(const std::string& path)` (`common/file/file.cxx`)

Кроки виконання:
1. Викликає `spos.setFilename(path)` **до** перевірки розширення чи відкриття файлу.
2. Витягує `std::filesystem::path(path).extension().string()`.
3. Відхиляє будь-яке розширення, крім `.tk` або `.tkl`, винятком `std::runtime_error("Invalid file extension: " + extension + ". Expected .tk or .tkl")`.
4. Відкриває `std::ifstream input(path, std::ios::binary)`. Якщо `!input.is_open()`, кидає `std::runtime_error("Cannot open file: " + path)`.
5. Копіює `input.rdbuf()` у `std::stringstream`.
6. Перевіряє `input.bad()` і кидає `std::runtime_error("Failed to read file: " + path)` у разі збою вводу/виводу.
7. Повертає `buffer.str()`.

**Примітка:** завдяки бінарному режиму закінчення рядків CRLF (`\r\n`) зберігаються без змін; `lexer` обробляє `\r` як пробільний символ через `std::isspace`.

### 4.2 `SourceLocation` і `spos` (`common/sourcepos.hxx`)

```cpp
class SourceLocation {
private:
    std::string filename;
    uint32_t line;
    uint32_t column;

    SourceLocation() = default;
    SourceLocation(const SourceLocation&) = delete;
    SourceLocation& operator=(const SourceLocation&) = delete;
    SourceLocation(SourceLocation&&) = delete;
    SourceLocation& operator=(SourceLocation&&) = delete;
public:
    void addColumn();
    void addLine();
    void setFilename(const std::string& value);
    void setLine(uint32_t value);
    void setColumn(uint32_t value);
    const std::string& getFilename() const;
    uint32_t getLine() const;
    uint32_t getColumn() const;
};

inline SourceLocation& spos;
```

**Критичний перевірений дефект:** `inline SourceLocation& spos;` оголошує змінну-посилання **без ініціалізатора**. У C++20 це некоректна конструкція (`declaration of reference variable 'spos' requires an initializer`), а конструктор `SourceLocation` є `private` без фабричного методу, тому жодна одиниця трансляції, що включає `sourcepos.hxx`, не скомпілюється в поточному вигляді.

Крім того, `line` і `column` не мають ініціалізаторів за замовчуванням (`= 1` або `= 0`), а `spos` є глобальним змінюваним станом — тож паралельна або вкладена токенізація (як у `SourceLoader::expandFile`) перезаписує той самий курсор.

## 5. Публічний API та інтерфейси

| Символ | Файл | Сигнатура |
|---|---|---|
| `file::readFile` | `common/file/file.hxx` | `std::string readFile(const std::string& path)` |
| `SourceLocation::addColumn` | `common/sourcepos.hxx` | `void addColumn()` |
| `SourceLocation::addLine` | `common/sourcepos.hxx` | `void addLine()` |
| `SourceLocation::setFilename` | `common/sourcepos.hxx` | `void setFilename(const std::string& value)` |
| `SourceLocation::setLine` | `common/sourcepos.hxx` | `void setLine(uint32_t value)` |
| `SourceLocation::setColumn` | `common/sourcepos.hxx` | `void setColumn(uint32_t value)` |
| `SourceLocation::getFilename` | `common/sourcepos.hxx` | `const std::string& getFilename() const` |
| `SourceLocation::getLine` | `common/sourcepos.hxx` | `uint32_t getLine() const` |
| `SourceLocation::getColumn` | `common/sourcepos.hxx` | `uint32_t getColumn() const` |
| `spos` | `common/sourcepos.hxx` | `inline SourceLocation& spos;` *(дефект: неініціалізоване посилання)* |

## 6. Приклади та сценарії використання

```cpp
file reader;
std::string content = reader.readFile("program.tk");
```

Зверніть увагу: `file::readFile` чутливий до регістру розширення (наприклад, `.TK` буде відхилено).

## 7. Обмеження

- **Помилка компіляції в `spos`:** `inline SourceLocation& spos;` не має ініціалізатора, а конструктор `SourceLocation()` є `private`.
- **Немає позицій на кожен токен:** `struct token` зберігає лише `TokenType` і `lexeme`, тож оновлення `spos` втрачаються одразу після переходу до наступного символу.
- **Перезапис при вкладеному завантаженні:** `SourceLoader` змінює `spos` при відкритті вкладених `inc`/`use` файлів і не відновлює позицію батьківського файлу.
- **Неповна перевірка помилки читання:** перевіряється лише `input.bad()`, а не `fail()`.
- **Опечатка в шляху CMake:** кореневий `CMakeLists.txt` додає `common/getSource` замість `common/source`.

---

**Пов’язані матеріали:** [Індекс фронтенду](index.md) · [SourceLoader](source-loader.md) · [Лексер](lexer.md) · [Двигун діагностики](../diagnostics/diagnostics-engine.md) · [Перевірені проблеми](../development/verified-issues.md)
