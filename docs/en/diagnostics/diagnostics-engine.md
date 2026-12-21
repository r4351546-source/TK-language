# Diagnostics Engine

**Language:** English | [Українська](../../uk/diagnostics/diagnostics-engine.md)

---

## 1. Introduction

**Location:** `compiler/tkc_diagnostics/{diagnostic_types.hxx, diagnostics_definitions.hxx, src/diagnostic_code_generator.cxx}`  
**CMake target:** `tkc_diagnostic`

This component defines compiler diagnostic metadata types and generates random 6-character alphanumeric diagnostic identifiers.

## 2. Purpose and Responsibilities

- Enumerate compiler subsystems and severity levels.
- Bundle `(subsystem, level, SourceLocation)` into `diagnostic_info`.
- Generate unique-attempt diagnostic codes from `[0-9A-Z]`.

## 3. Architecture

`tkc_diagnostics` depends on `compiler/tkc_frontend/common/sourcepos.hxx` (`SourceLocation`). No other subsystem includes `tkc_diagnostics`.

## 4. Internal Implementation

### 4.1 Taxonomy (`diagnostic_types.hxx`)

```cpp
enum class subsystem {
    lexer,
    parser,
    semantic,
    safetifier,
    limits, // planned feature
    source_loader,
    linker
};

enum class level {
    error,
    warning,
    help,
    internal,
    fatal
};
```

*(Note: `ir` / `middleend` and `sair` are not listed in `enum class subsystem`; `limits` and `linker` are planned components.)*

### 4.2 Data Types (`diagnostics_definitions.hxx`)

```cpp
class diagnostic_code_gen {
public:
    std::string generate_code();
};

static std::vector<std::string> diagnostic_codes;

struct diagnostic_info {
    subsystem subsystem;
    level level;
    SourceLocation location;
};
using diagnostic = diagnostic_info;

struct diagnostics {
    diagnostic throw_diagnostic(diagnostic diagnostic);
};
```

**Verified compile and design defects:**
1. **`SourceLocation` is non-copyable and has a private default constructor:** Embedding `SourceLocation location;` by value inside `diagnostic_info` prevents default-constructing or copying `diagnostic_info` and breaks passing `diagnostic` by value in `throw_diagnostic(diagnostic)`.
2. **Header-scope `static std::vector<std::string> diagnostic_codes;`:** Creates a separate copy of the vector in **every** translation unit that includes `diagnostics_definitions.hxx`, breaking cross-TU uniqueness.
3. **`diagnostics::throw_diagnostic` is declared but never defined.**
4. **Missing `return` on collision in `diagnostic_code_gen::generate_code()`:**
   ```cpp
   if (find == diagnostic_codes.end()) {
       diagnostic_codes.push_back(code);
   } else {
       diagnostic_code_gen::generate_code(); // return value discarded!
   }
   return code; // returns the COLLIDING code instead!
   ```
5. **Minor note:** `code.reserve(12)` reserves 12 bytes even though only 6 characters are generated, and `chars.size() - 1` produces a `-Wconversion` narrowing warning from `size_t` to `int` under `-Wconversion`.
6. **Non-deterministic random codes:** Uses `std::random_device` + `std::mt19937`, so generated codes cannot be matched across runs or documented as stable error IDs (like `E0001`).

## 5. Public API and Interfaces

- `enum class subsystem`
- `enum class level`
- `class diagnostic_code_gen` (`std::string generate_code()`)
- `struct diagnostic_info` / `using diagnostic = diagnostic_info;`
- `struct diagnostics` (`diagnostic throw_diagnostic(diagnostic)` — **undefined**)

## 6. Examples and Usage Scenarios

Because `SourceLocation` is non-copyable and `spos` is uninitialized, `diagnostic_info` and `throw_diagnostic` cannot currently be instantiated or called. Only `diagnostic_code_gen::generate_code()` has an implementation body.

## 7. Limitations

- **Cannot instantiate/pass `diagnostic_info`** due to non-copyable `SourceLocation` member by value.
- **Collision bug** in `diagnostic_code_gen::generate_code()`.
- **Per-TU `static` vector** in header instead of a single shared store.
- **Missing implementation** of `diagnostics::throw_diagnostic`.
- **No message text, fix-it hint, span, or formatting logic.**
- **Zero integration** with frontend, semantic, IR, or SAIR.

---

**Related:** [Diagnostics Index](index.md) · [Common and Source Location](../frontend/common-and-source-location.md) · [Verified Issues](../development/verified-issues.md)
