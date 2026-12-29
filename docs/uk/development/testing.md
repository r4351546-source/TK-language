# Тестування

**Мова:** Українська | [English](../../en/development/testing.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_frontend/{common,lexer,parser}/tests/`  
**Фреймворк:** CTest із власними легкими виконуваними файлами (без GoogleTest/Catch2).

Чотири тестові програми розміщено в підкаталогах `tkc_frontend`.

## 2. Призначення та відповідальності

Перевіряти збереження назви файлу, рядка та стовпця в `SourceLocation`, сканування токенів у `lexer`, рекурсивне розгортання `inc` та обробку відсутніх файлів у `SourceLoader`, а також побудову AST і відхилення некоректного синтаксису у `parser`.

## 3. Архітектура

| Назва тесту (CTest) | Фактичний файл | Ціль лінкування у CMake | Аргументи |
|---|---|---|---|
| `source_location_test` | `compiler/tkc_frontend/common/tests/test_source_location.cxx` | Лише заголовковий файл | *(немає)* |
| `source_loader_test` | `compiler/tkc_frontend/common/tests/test_source_loader.cxx` *(у CMake застаріле `common/source/tests/...`)* | `tkc_frontend` | `${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/source_loader` *(застарілий; фактично: `common/tests/fixtures/source_loader`)* |
| `lexer_test` | `compiler/tkc_frontend/lexer/tests/test_lexer.cxx` | `tkc_frontend` | *(немає)* |
| `parser_test` | `compiler/tkc_frontend/parser/tests/test_parser.cxx` | `tkc_parser` *(невизначена ціль; має бути `tkc_frontend`)* | *(немає)* |

## 4. Внутрішня реалізація

### 4.1 `lexer/tests/test_lexer.cxx`

Містить 14 тест-кейсів через `expectTokens(scanner, name, source, expected)` (автоматично додає `{tokenType::eof, ""}` і перевіряє точні пари `(TokenType, lexeme)`):

1. `keywords` (20 ключових слів — **пропущено `mut`**)
2. `identifiers`
3. `numeric literals`
4. `operators and punctuation` (усі 26 токенів операторів/пунктуації)
5. `string literals` (включно з `\"` та `\\`)
6. `character literals` (включно з `\n`, `\'`, `\\`)
7. `whitespace and line comments`
8. `invalid characters` (`@`, `:`, `|`, `.`)
9. `malformed character literals` (`''`, `'ab'`, `'x`)
10. `unterminated string` (`"unfinished`)
11. `empty input`
12. `comment-only input`
13. `lexer reuse: keyword`
14. `lexer reuse: identifier`

**Перевірений дефект тесту:** `expectTokens()` викликає `scanner.mainlexer(source)` з **1 аргументом**, тоді як `lexer::mainlexer` тепер вимагає **2 аргументи**: `(const std::string& source, std::string source_name)`.

### 4.2 `common/tests/test_source_loader.cxx` та фікстури

Перевіряє:
- `parts/two.tk` → `second;`
- `parts/one.tk` → `first; second;` (вкладений відносний `inc`)
- `main.tk` → `start; first; second; middle; second; first; second; end;` (перевіряє, що `inc` **не** дедуплікується)
- `missing.tk` → викидає `std::runtime_error` зі згадкою `"absent.tk"`

Шлях `#include "source/source_loader.hxx"` тепер відповідає нижньому регістру `source/`, а `common/tests/fixtures/source_loader/main.tk` тепер містить розкоментовані `start;`, `middle;` та `end;`.

### 4.3 `parser/tests/test_parser.cxx`

Передає токени безпосередньо в `parser(&input).mainparse()` (минаючи `lexer` і `SourceLoader`) та перевіряє:
- Порожня програма дає нуль інструкцій.
- Оголошення змінної та пріоритет операторів (`int n = 1 + 2 * 3;`).
- Оголошення алокації в купі (`new int value = 42;`) проти `newExpr` (`new ptr int(0);`).
- Оголошення функції з параметром, `if`, вкладеним `callExpr` і `return`.
- Відхилення некоректного синтаксису (`int;`, `fn`, `new ptr`, `1 +`, `{`, `class Box {}`).

### 4.4 Прогалини покриття

Наступні підсистеми наразі мають **нуль** тестів:
- `tkc_global_object_register` (`GOR`)
- `semantic` (`Type`, `symbol`, `smbTable`, `analyzer`)
- `tkc_ir_middleend` (`IRBuilder`, `verifyBlock`/`verifyFunction`/`verifyModule`)
- `safetifier/state` (`MemoryState`, `MemoryStateMerger`)
- `safetifier/cfg` (`cfgBuild`, `dataflowAnalysis`, `DataFlowSolver`)
- `safetifier/sair/analyses/uaf` (`analyzeUAF`)
- `tkc_diagnostics` (`diagnostic_code_gen`, `throw_diagnostic`)
- `SourceLoader` — розв’язання `use`, виявлення циклів і `MAX_INCLUDE_DEPTH`
- `file::readFile` — відхилення розширень і помилки читання

## 5. Публічний API та інтерфейси

Кожен тестовий виконуваний файл визначає власний `main()` і повертає стандартні коди завершення процесу для CTest.

## 6. Приклади та сценарії використання

Тест `SourceLocation` можна запустити окремо від збірки компілятора.

```sh
cmake -S compiler/tkc_frontend/common/tests -B build/common-tests
cmake --build build/common-tests
ctest --test-dir build/common-tests --output-on-failure
```

Після виправлення дефектів збирання та компіляції тести запускаються через:

```sh
ctest --test-dir build --output-on-failure
```

*(Примітка: виконання тестів під час цього суто документаційного аудиту не виконувалося.)*

## 7. Обмеження

- **Застарілі шляхи тестів і ціль лінкування** у `compiler/tkc_frontend/CMakeLists.txt`.
- **Виклик `mainlexer(source)` з 1 аргументом** у `test_lexer.cxx` і `source_loader.cxx`.
- **Ключове слово `mut` не протестовано** в `test_lexer.cxx`.
- **Немає модульних тестів** для GOR, семантичного аналізатора, IR, Safetifier, SAIR і діагностики.

---

**Пов’язані матеріали:** [Індекс розробки](index.md) · [Система збирання](build-system.md) · [Лексер](../frontend/lexer.md) · [Парсер](../frontend/parser.md) · [SourceLoader](../frontend/source-loader.md) · [Перевірені проблеми](verified-issues.md)
