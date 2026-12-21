# Тестування

**Мова:** Українська | [English](../../en/development/testing.md)

---

## 1. Вступ

**Розташування:** `tests/`  
**Фреймворк:** CTest із власними автономними виконуваними файлами (без сторонніх бібліотек на кшталт GoogleTest/Catch2).

У репозиторії є три набори тестів: `lexer_test`, `parser_test` і `source_loader_test`.

## 2. Призначення та відповідальність

Перевіряти поведінку токенізації `lexer` та рекурсивного розгортання `inc` / обробки відсутнього файлу у `SourceLoader`.

## 3. Архітектура

| Назва тесту (CTest) | Файл | Підключені цілі | Аргументи |
|---|---|---|---|
| `lexer_test` | `tests/test_lexer.cxx` | `tkc_lexer`, `tkc_includes` | *(немає)* |
| `parser_test` | `tests/test_parser.cxx` | `tkc_parser`, `tkc_includes` | *(немає)* |
| `source_loader_test` | `tests/test_source_loader.cxx` | `tkc_include_sourcre_get`, `tkc_includes` | `${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/source_loader` |

## 4. Внутрішня реалізація

### 4.1 `tests/test_lexer.cxx`

Містить 14 тест-кейсів через допоміжну функцію `expectTokens(...)` (автоматично додає `{tokenType::eof, ""}` і звіряє кількість, типи та лексеми токенів):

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

Повертає `EXIT_SUCCESS`, якщо `failed == 0`, інакше `EXIT_FAILURE`.

### 4.2 `tests/test_source_loader.cxx` і фікстури

Перевіряє:
- `parts/two.tk` → `second;`
- `parts/one.tk` → `first; second;` (вкладений відносний `inc`)
- `main.tk` → `start; first; second; middle; second; first; second; end;` (підтверджує відсутність дедуплікації `inc`)
- `missing.tk` → кидає `std::runtime_error` зі згадкою `"absent.tk"`

**Перевірені дефекти тестів:**
1. **Регістрозалежний `#include`:** рядок 1 у `test_source_loader.cxx` використовує `#include "Source/source_loader.hxx"` із великою `S`, тоді як каталог має назву `source/` (збій на Linux).
2. **Розбіжність фікстури `tests/fixtures/source_loader/main.tk`:**
   ```text
   //start;
   inc "parts/one.tk";
   //middle;
   inc "parts/two.tk";
   inc "parts/one.tk";
   //end;
   ```
   `start;`, `middle;` і `end;` закоментовано через `//` (це зроблено в коміті `a05a935`, `[fix] fix syntax in main.tk`, після того як PR #17 додав тест у `f4fd3b5`), тому лексер повністю їх ігнорує — це прямо суперечить очікуванню `test_source_loader.cxx`!

### 4.3 `tests/test_parser.cxx`

Тест передає токени безпосередньо парсеру й перевіряє структуру AST, пріоритет операторів, вкладені виклики та синтаксичні помилки. Він також перевіряє, що `new int value = 42;` оголошує змінну, а `new ptr int(0);` утворює вираз. Щоб запустити тест незалежно від лексера й завантажувача вихідного коду, виконайте ці команди в кореневому каталозі репозиторію.

```sh
c++ -std=c++20 -Icompiler/tkc_frontend -Icompiler/tkc_frontend/parser \
    compiler/tkc_frontend/parser/src/parser.cxx compiler/tkc_frontend/parser/src/memory.cxx \
    tests/test_parser.cxx -o parser_test
./parser_test
```

### 4.4 Прогалини покриття

Наступні підсистеми наразі мають **нульове** покриття тестами:
- `semantic` (`Type`, `symbol`, `smbTable`, `analyzer`)
- `tkc_ir_middleend` (`IRBuilder`, `verifyBlock`/`verifyFunction`/`verifyModule`)
- `safetifier/state` (`MemoryState`, `MemoryStateMerger`)
- `safetifier/sair` (`cfgBuild`, `dataflowAnalysis`, `DataFlowSolver`, `analyzeUAF`)
- `tkc_diagnostics` (`diagnostic_code_gen`)
- `SourceLoader`: директива `use`, виявлення циклів, `MAX_INCLUDE_DEPTH`
- `file::readFile`: відхилення розширень і помилки читання

## 5. Публічний API та інтерфейси

Кожен тестовий виконуваний файл визначає власний `main()` і повертає стандартний код виходу для CTest.

## 6. Приклади та сценарії використання

Після усунення дефектів збирання та фікстур запуск здійснюється командою:

```sh
ctest --test-dir build --output-on-failure
```

*(Примітка: у межах цього аудиту документації запуск тестів не виконувався і не стверджується.)*

## 7. Обмеження

- **Фікстура `main.tk` суперечить тесту `test_source_loader.cxx`.**
- **Регістрозалежний `#include`** `"Source/source_loader.hxx"` не працюватиме на Linux.
- **Ключове слово `mut` не перевіряється** у `test_lexer.cxx`.
- **Відсутні модульні тести** для семантики, IR, Safetifier, SAIR і діагностики.

---

**Пов’язані матеріали:** [Індекс розробки](index.md) · [Система збирання](build-system.md) · [Лексер](../frontend/lexer.md) · [SourceLoader](../frontend/source-loader.md) · [Перевірені проблеми](verified-issues.md)
