# Система збирання

**Мова:** Українська | [English](../../en/development/build-system.md)

---

## 1. Вступ

**Розташування:** `CMakeLists.txt`, `cmake/compiler_options.cmake`, локальні `CMakeLists.txt` компонентів та `eco.toml`

TK Language використовує **CMake >= 3.20** і стандарт **C++20** (`CMAKE_CXX_STANDARD_REQUIRED ON`, `CMAKE_CXX_EXTENSIONS OFF`) із жорстко заданим `set(CMAKE_CXX_COMPILER "g++")`.

## 2. Призначення та відповідальність

Координувати модульні статичні бібліотеки підсистем компілятора, поширювати каталоги заголовків через `INTERFACE`-ціль `tkc_includes` і реєструвати модульні тести CTest за прапорцем `BUILD_TESTING`.

## 3. Архітектура

### 3.1 Мапа цілей CMake

| Ціль | Тип | `CMakeLists.txt` | Джерела | Залежності |
|---|---|---|---|---|
| `tkc_includes` | `INTERFACE` | Кореневий `CMakeLists.txt` | *(лише include-каталоги)* | — |
| `tkc_lexer` | `STATIC` | `compiler/tkc_frontend/lexer/CMakeLists.txt` | `src/lexer.cxx`, `src/read_identifiers.cxx`, `src/read_operators.cxx` | `tkc_includes`, `tkc_file_source` |
| `tkc_parser` | `STATIC` | `compiler/tkc_frontend/parser/CMakeLists.txt` | `src/memory.cxx`, `src/parser.cxx` | `tkc_includes` |
| `tkc_file_source` | `STATIC` | `compiler/tkc_frontend/common/CMakeLists.txt` | `file/file.cxx` | `tkc_includes` |
| `tkc_include_sourcre_get` | `STATIC` | `compiler/tkc_frontend/common/CMakeLists.txt` | `source/source_loader.cxx` | `tkc_includes`, `tkc_lexer`, `tkc_file_source` |
| `tkc_ir` | `STATIC` | `compiler/tkc_ir_middleend/CMakeLists.txt` | `ir/ir.cxx`, `ir/alloc_free.cxx` | `tkc_includes` |
| `tkc_semantic` | `STATIC` | `compiler/tkc_static_analysis/semantic/CMakeLists.txt` | `analyzer/{analyzer,statements,expressions,variables}.cxx`, `type/type.cxx`, `symbol/symbol.cxx`, `symboltable/smb.cxx` | `tkc_includes` |
| `tkc_sftr_sair` | `STATIC` | `safetifier/CMakeLists.txt` **І** `safetifier/sair/CMakeLists.txt` *(дублікат!)* | Див. §4.1 | `tkc_includes` |
| `tkc_sftr_state` | `STATIC` | `safetifier/state/CMakeLists.txt` | `src/allocation.cxx`, `src/memory_state_merging.cpp`, `src/pointer.cpp` | `tkc_includes` |
| `tkc_sftr_uaf_analysis` | `STATIC` | `safetifier/sair/analyses/CMakeLists.txt` *(не підключено)* | `uaf/uaf.cpp` | `tkc_includes` |
| `tkc_diagnostic` | `STATIC` | `compiler/tkc_diagnostics/CMakeLists.txt` | `src/diagnostic_code_generator.cxx` | `tkc_includes` |
| `lexer_test` | `EXECUTABLE` | Кореневий `CMakeLists.txt` (`BUILD_TESTING`) | `tests/test_lexer.cxx` | `tkc_lexer`, `tkc_includes` |
| `source_loader_test` | `EXECUTABLE` | Кореневий `CMakeLists.txt` (`BUILD_TESTING`) | `tests/test_source_loader.cxx` | `tkc_include_sourcre_get`, `tkc_includes` |

*(Примітка: `compiler/tkc_frontend/CMakeLists.txt` визначає порожню ціль `tkc_frontend`, але кореневий `CMakeLists.txt` не викликає `add_subdirectory(compiler/tkc_frontend)`.)*

## 4. Внутрішня реалізація

### 4.1 Перевірені дефекти CMake

1. **Дубльоване ім’я цілі `tkc_sftr_sair`:** оголошено одночасно у `safetifier/CMakeLists.txt` (без сирцевих файлів) та у `safetifier/sair/CMakeLists.txt`. CMake відхиляє дублікат на етапі конфігурації.
2. **Застарілі шляхи в `sair/CMakeLists.txt`:** вказано `analysis/cfg.cpp`, `analysis/dataflow/...` замість `cfg/analysis/cfg.cpp`, `cfg/analysis/dataflow/...`.
3. **Відсутній `add_subdirectory(analyses)`** у `sair/CMakeLists.txt`: `tkc_sftr_uaf_analysis` не збирається.
4. **Застарілий include-шлях у кореневому `CMakeLists.txt`:** `tkc_includes` містить `common/getSource` замість `common/source`.
5. **Відсутній корінь репозиторію в `tkc_includes`**, який потрібен збірним заголовкам `include/*.hxx`.
6. **Порядок лінкування цілей:** кореневий `CMakeLists.txt` викликає `target_link_libraries(tkc_file_source ...)` одразу після `add_library(tkc_includes INTERFACE)`, хоча `tkc_file_source` уже лінкує `tkc_includes` у власному `CMakeLists.txt`.
7. **Опечатки в назвах цілей:** `tkc_include_sourcre_get` (`sourcre`) та `tkc_diagnostic` (однина відносно `tkc_diagnostics/`).

### 4.2 Опції компілятора (`cmake/compiler_options.cmake`)

Визначає функцію `set_compiler_options(TARGET_NAME)`:
- Для GCC (`CMAKE_CXX_COMPILER_ID MATCHES "GNU"`): `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`.
- Для конфігурацій: `-O0` (`Debug`), `-O3` (`Release`).
- **Примітка:** ця функція **ніде не викликається** для жодної цілі репозиторію!

### 4.3 Метадані `eco.toml` проти фактичного коду

| Поле `eco.toml` | Значення | Перевірена реальність |
|---|---|---|
| `[compiler.components] safetifier` | `true` | Часткові основи; дефекти збирання й логіки |
| `[compiler.components] codegen` | `false` | Підтверджено: відсутній |
| `[features] limits`, `temp`, `ods`, `type_inference` | `"planned"` | Підтверджено: відсутні |
| `[development] branch` | `"stabletk"` | Локальна гілка `.git/HEAD` — `maintk` |
| `[development] ci` | `true` | Каталог `.github/` відсутній у цьому локальному дереві |

## 5. Публічний API та інтерфейси

Не є C++ API; інтерфейсом збирання виступають цілі CMake та `set_compiler_options(TARGET_NAME)`.

## 6. Приклади та сценарії використання

Стандартні команди CMake/CTest (зараз заблоковані дефектами з [Перевірені проблеми](verified-issues.md)):

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## 7. Обмеження

- **Не конфігурується / не збирається в поточному вигляді** через дублікат `tkc_sftr_sair`, застарілі шляхи `sair/CMakeLists.txt`, `spos`, `isHeapAllocationDeclaration`, дублікат методів `worklist` і застарілі `#include`.
- **`set_compiler_options()` не використовується.**
- **Жорстко заданий `g++`** перевизначає системний вибір компілятора.
- **Відсутня виконувана ціль `tkc`** та правила встановлення (`install`).

---

**Пов’язані матеріали:** [Індекс розробки](index.md) · [Тестування](testing.md) · [Перевірені проблеми](verified-issues.md) · [Еволюція репозиторію](../architecture/repository-evolution.md)
