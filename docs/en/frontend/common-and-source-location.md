# Common Infrastructure and Source Location

**Language:** English | [Українська](../../uk/frontend/common-and-source-location.md)

---

## 1. Introduction

**Location:** `compiler/tkc_frontend/common/`

The `common` directory provides file loading (`file`), shared source-position tracking (`SourceLocation`), and hosts `SourceLoader` (documented separately in [SourceLoader](source-loader.md)).

## 2. Purpose and Responsibilities

- **`file`** validates source-file extensions (`.tk` or `.tkl`), opens files in binary mode, reads their entire contents into a `std::string`, and records the filename in `spos`.
- **`SourceLocation`** models a `(filename, line, column)` cursor intended as a singleton shared by `file`, `lexer`, and `tkc_diagnostics`.

## 3. Architecture

- `file` depends on `common/sourcepos.hxx`.
- `lexer` depends on both `file/file.hxx` and `common/sourcepos.hxx`.
- `tkc_diagnostics` depends on `common/sourcepos.hxx`.

## 4. Internal Implementation

### 4.1 `file::readFile(const std::string& path)` (`common/file/file.cxx`)

Execution steps:
1. Calls `spos.setFilename(path)` **before** validating the extension or opening the file.
2. Extracts `std::filesystem::path(path).extension().string()`.
3. Rejects any extension other than `.tk` or `.tkl` by throwing `std::runtime_error("Invalid file extension: " + extension + ". Expected .tk or .tkl")`.
4. Opens `std::ifstream input(path, std::ios::binary)`. If `!input.is_open()`, throws `std::runtime_error("Cannot open file: " + path)`.
5. Copies `input.rdbuf()` into a `std::stringstream`.
6. Checks `input.bad()` and throws `std::runtime_error("Failed to read file: " + path)` on I/O failure.
7. Returns `buffer.str()`.

**Note:** Because binary mode is used, CRLF line endings (`\r\n`) are preserved verbatim; `lexer` handles `\r` as whitespace via `std::isspace`.

### 4.2 `SourceLocation` and `spos` (`common/sourcepos.hxx`)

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

**Critical verified defect:** `inline SourceLocation& spos;` declares a reference variable with **no initializer**. In C++20 this is ill-formed (`declaration of reference variable 'spos' requires an initializer`), and `SourceLocation`'s constructor is `private` with no factory method, so no translation unit including `sourcepos.hxx` can compile cleanly as written.

Additionally, `line` and `column` lack default member initializers (`= 1` or `= 0`), and `spos` is global mutable state—so concurrent or nested lexing (as happens inside `SourceLoader::expandFile`) overwrites the same filename/line/column cursor.

## 5. Public API and Interfaces

| Symbol | File | Signature |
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
| `spos` | `common/sourcepos.hxx` | `inline SourceLocation& spos;` *(defect: uninitialized reference)* |

## 6. Examples and Usage Scenarios

```cpp
file reader;
std::string content = reader.readFile("program.tk");
```

Note that `file::readFile` does not accept `.tk` extensions with different casing (e.g., `.TK`) because string comparison is exact.

## 7. Limitations

- **Compile-breaking `spos` declaration:** `inline SourceLocation& spos;` has no initializer, and `SourceLocation()` is private.
- **No per-token locations:** `struct token` stores only `TokenType` and `lexeme`, so `spos` changes are discarded as soon as the lexer advances.
- **Nested overwrite:** `SourceLoader` mutates `spos` whenever a nested `inc`/`use` file is loaded and does not restore the parent file's location.
- **Non-atomic read error check:** Only `input.bad()` is checked (not `fail()`).
- **CMake include-path typo:** Root `CMakeLists.txt` adds `common/getSource` instead of `common/source`.

---

**Related:** [Frontend Index](index.md) · [SourceLoader](source-loader.md) · [Lexer](lexer.md) · [Diagnostics Engine](../diagnostics/diagnostics-engine.md) · [Verified Issues](../development/verified-issues.md)
