# SourceLoader

**Language:** English | [Українська](../../uk/frontend/source-loader.md)

---

## 1. Introduction

**Location:** `compiler/tkc_frontend/common/source/source_loader.{hxx,cxx}`  
**CMake target:** `tkc_include_sourcre_get` *(note spelling)*

`SourceLoader` reads an entry TK source file, tokenizes it with `lexer`, recursively expands `inc` and `use` directives into a single flat token stream, detects circular dependencies, enforces a maximum include depth of `256`, and deduplicates standard-library `use` imports.

## 2. Purpose and Responsibilities

- Isolate file acquisition and directive expansion from `parser`.
- Enforce that `parser` receives a directive-free token stream ending with exactly one `tokenType::eof`.
- Resolve relative `inc` paths relative to the **including** file's parent directory.
- Resolve `use tklib::<module>;` directives against the platform standard-library root.

## 3. Architecture

```mermaid
flowchart TD
    LOAD["load(entryFile)"] --> EXP["expandFile(path, includeStack, importedModules, output)"]
    EXP --> DEPTH{"includeStack.size() >= 256?"}
    DEPTH -- Yes --> ERR1["throw runtime_error"]
    DEPTH -- No --> NORM["normalizePath(path)"]
    NORM --> CYC{"in includeStack?"}
    CYC -- Yes --> ERR2["throw runtime_error (circular dependency)"]
    CYC -- No --> PUSH["push_back(absolutePath)"]
    PUSH --> READ["file::readFile() + lexer::mainlexer()"]
    READ --> LOOP{"For each token != eof"}
    LOOP -- INC --> INC["decodeStringLiteral() + ';'\nresolve relative to parent_path\nexpandFile() (NO dedup)"]
    LOOP -- USE --> USE["resolveStandardLibrary() + ';'\nnormalizePath()\nif not in importedModules:\n  expandFile(), then insert"]
    LOOP -- Other --> OUT["output.push_back(token)"]
    INC --> LOOP
    USE --> LOOP
    OUT --> LOOP
    LOOP -- Done --> POP["pop_back(includeStack)"]
    POP --> EOF["append single tokenType::eof (in load())"]
```

## 4. Internal Implementation

### 4.1 Path Normalization (`normalizePath`)

```cpp
std::filesystem::weakly_canonical(std::filesystem::absolute(path))
```

Using `weakly_canonical` ensures symlinks and `..` segments are normalized for cycle detection and deduplication even if the target file does not yet exist (allowing `file::readFile` to raise the open-file error).

### 4.2 String Literal Decoding (`decodeStringLiteral`)

- Requires `literal.size() >= 2`, starting and ending with `'"'`.
- Unescapes only `\"` and `\\` within the literal body; other backslash sequences are copied verbatim.
- Throws `std::runtime_error("Include path cannot be empty")` if the decoded result is empty.

### 4.3 Standard-Library Root (`standardLibraryRoot`)

- **Windows (`#ifdef _WIN32`):**
  ```cpp
  return Path("C:\TKlang\tklib\stdlib");
  ```
  **Verified defect:** The backslashes are **not escaped** in the string literal (`\T`, `\t`, `\s`). `\t` becomes a tab character, while `\T` and `\s` are invalid/non-standard escape sequences.
- **Non-Windows (`#else`):** reads `std::getenv("HOME")`. If null or empty, throws `std::runtime_error("Cannot resolve HOME environment variable")`. Otherwise returns `Path(home) / ".TKlang" / "tklib" / "stdlib"`.

### 4.4 `use` Resolution Algorithm (`resolveStandardLibrary`)

1. Expects `tokens[index].TokenType == tokenType::IDENTIFIER`.
2. Loops while `tokens[index].TokenType == tokenType::scope` (`::`), consuming `::` and another `IDENTIFIER`.
3. Enforces `components.size() == 2 && components[0] == "tklib"`.
4. Returns `standardLibraryRoot() / (components[1] + ".tk")`.

*(Note: only `.tk` is appended, never `.tkl`, and nested namespaces like `tklib::a::b` are rejected.)*

### 4.5 Cycle Detection, Depth Limit, and Exception Safety

```text
function expandFile(path, includeStack, importedModules, output):
    if |includeStack| >= 256: throw Maximum include depth exceeded
    abs = normalizePath(path)
    if abs in includeStack: throw Circular dependency detected
    includeStack.push_back(abs)
    try:
        tokens = lexer().mainlexer(file().readFile(abs))
        iterate tokens until eof:
            INC:  parse STRING_LITERAL ';', expand target (no dedup)
            USE:  parse tklib::name ';', normalize target,
                  if target not in importedModules:
                      expandFile(target, ...)
                      importedModules.insert(target)   // only after success
            else: output.push_back(token)
    catch (...):
        includeStack.pop_back()
        rethrow
    includeStack.pop_back()
```

**Important invariants:**
- `inc` directives are **never** deduplicated: including the same leaf file twice expands its tokens twice (as intended by `tests/test_source_loader.cxx`).
- `use` directives are inserted into `importedModules` **only after** `expandFile` succeeds, preventing a failed import from poisoning state if caught later.
- Inner `eof` tokens are stripped; `load()` appends exactly one `{tokenType::eof, ""}` at the end.
- **Complexity:** For include depth $d$ and expanded token count $T$, cycle checking via `std::find` on `includeStack` costs $O(d)$ per include (capped at $d \le 256$), and `importedModules` lookup is $O(1)$ average via `std::unordered_set<Path>`.

## 5. Public API and Interfaces

| Symbol | Visibility | Signature |
|---|---|---|
| `SourceLoader::MAX_INCLUDE_DEPTH` | Private | `static constexpr size_t MAX_INCLUDE_DEPTH = 256` |
| `SourceLoader::load` | Public | `std::vector<token> load(const Path& entryFile)` |

## 6. Examples and Usage Scenarios

```cpp
SourceLoader loader;
std::vector<token> stream = loader.load("tests/fixtures/source_loader/main.tk");
```

Supported directive syntax:
- `inc "parts/one.tk";`
- `inc "sub/file.tkl";`
- `use tklib::ios;`

## 7. Limitations

- **Unescaped Windows path literal:** `Path("C:\TKlang\tklib\stdlib")` in `standardLibraryRoot()` contains unescaped backslashes (`\t` becomes a tab character).
- **Fixed two-component `use` path:** Only `tklib::<name>` resolving to `<root>/<name>.tk` is accepted; `.tkl` stdlib files and deeper namespaces fail.
- **Commented note mismatch:** The code comment says `binaries/ios.tk`, while implementation appends `<name>.tk` directly under `stdlib`.
- **Missing `#include <functional>` / `std::hash<std::filesystem::path>`:** On older standard library implementations, `std::unordered_set<std::filesystem::path>` may require care, though C++20 libstdc++/libc++ generally provides `std::hash<std::filesystem::path>`.
- **No `inc` deduplication or include-guard mechanism.**
- **No source-location preservation** across included files.
- **CMake target spelling:** Built as `tkc_include_sourcre_get` (typo in `common/CMakeLists.txt`).

---

**Related:** [Frontend Index](index.md) · [Common and Source Location](common-and-source-location.md) · [Lexer](lexer.md) · [Testing](../development/testing.md) · [Verified Issues](../development/verified-issues.md)
