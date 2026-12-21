# Еволюція репозиторію

**Мова:** Українська | [English](../../en/architecture/repository-evolution.md)

---

## 1. Вступ

Ця сторінка узагальнює перевірену архітектурну історію за результатами read-only команди `git log` (останні 40 комітів гілки `maintk`) та пояснює походження застарілих шляхів і коментарів у поточному дереві файлів.

## 2. Призначення та відповідальність

Контриб’ютори регулярно стикаються з невідповідними `#include`, застарілими коментарями або старими записами CMake. Розуміння недавніх рефакторингів допомагає відрізнити актуальні шляхи від історичних залишків.

## 3. Архітектура

Поточна гілка у `.git/HEAD`: `maintk`.

> **Примітка:** `eco.toml` вказує `[development] branch = "stabletk"`, тоді як локально активна гілка у `.git/HEAD` — `maintk`.

## 4. Внутрішня реалізація

### 4.1 Ключові перевірені коміти (із `git log --oneline -n 40`)

| Префікс хешу | Опис | Архітектурний вплив |
|---|---|---|
| `3a81143` | `[safetifier/borrow] fix old realization and dublication of sources about memory state` | Усунуто дублювання моделі стану пам’яті між `borrow/` і `state/` |
| `b5103dc` | `[safetifier] implement borrow state start archtecture [lexer] ... add new token "mut"` | Додано `borrow/MemoryModel/state.h` і `tokenType::mut` (без реалізації в AST/парсері) |
| `6f6d5fe`–`c4bbca5` | Серія комітів UAF-аналізатора (`uaf.cpp`, `analyzeReturn` тощо) | Побудовано основу `safetifier/sair/analyses/uaf/` |
| `4e1e42f` | `[safetifier] im start make metod ... analyzeCall ... realization not full ... [source position] add global source position` | Підтверджує, що `analyzeCall()` є незавершеним WIP; додано глобальний `spos` |
| `f92d895` | `[source location] add mechanisms to find out source position and not big refactor` | Інтегровано `spos` у `file`/`lexer` |
| `97dfc77` | `[refactor] make new CMakeLists.txt for new paths and make new names for directories` | Проміжне перейменування каталогів і CMakeLists |
| `14f8ffb`–`21eedf2` | Додано `eco.toml`; ліцензію змінено з TKIPL на Apache-2.0 (`173751d`) | Оформлено метадані та ліцензування проєкту |
| `5826fc5`–`abdfa53` | Впровадження модульних CMakeLists | Створено окремі цілі статичних бібліотек |
| `f4fd3b5` / `1e34445` | PR #17: `[tests] cover SourceLoader include expansion` | Додано `test_source_loader.cxx` і тестові фікстури |
| `a05a935` | `[fix] fix syntax in main.tk` | Закоментовано `start;`, `middle;`, `end;` у `tests/fixtures/source_loader/main.tk`, що порушило очікування тесту |
| `d44112c` | `[docs] implement new ARCHITECTURE.md ... [source loader] make new paths for 'use' declaration` | Оновлено `SourceLoader::standardLibraryRoot()` |
| `170b585` | `[semantic] split analyzer functions analyzeVariable, analyzeExpression, analyzeStatement into separate files` | Виокремлено `variables.cxx`, `expressions.cxx`, `statements.cxx` |
| `91bc6a5` | `[diagnostics] implemented body for diagnostics engine` | Додано `diagnostic_code_generator.cxx` |
| `aad25c2` | `[cmake] implement CMakeLists.txt for diagnostics and remade old ... generate_code()` | Додано `compiler/tkc_diagnostics/CMakeLists.txt` і переписано `generate_code()` |
| `27caa17` | `[refactor] refactor structure of directories and files` | Реорганізовано підкаталоги в `tkc_frontend`, `tkc_ir_middleend`, `tkc_static_analysis`, `tkc_diagnostics`; перенесено `sair` у `safetifier/` |
| `e5b2620` | `[docs] update ARCHITECTURE.md` | Поточний коміт `HEAD` |

*(Виконано лише читання історії; жодних команд зміни стану Git не запускалося.)*

### 4.2 Залишки рефакторингу каталогів (`27caa173`)

Реструктуризація каталогів пояснює низку перевірених розбіжностей шляхів у поточному коді:

- `CMakeLists.txt` досі вказує `compiler/tkc_frontend/common/getSource` (фактичний каталог: `compiler/tkc_frontend/common/source`).
- `compiler/tkc_static_analysis/safetifier/sair/CMakeLists.txt` досі вказує `analysis/cfg.cpp` і `analysis/dataflow/...` (фактичний префікс: `cfg/analysis/...`).
- `cfg.cpp`, `dataflow.cxx`, `dataflowstate.cxx`, `transferFunctions.cxx` і `solver.cxx` досі містять `#include "safetifier/cfg/analysis/..."` замість `"safetifier/sair/cfg/analysis/..."`.
- Коментар у `compiler/tkc_frontend/ast/exprs.hxx` досі посилається на `compiler/parser/ast.hxx`.
- `include/sair.hxx` відображає **нові** шляхи в `compiler/tkc_static_analysis/safetifier/sair/`.
- `lexer.cxx` розділено на `lexer.cxx`, `read_identifiers.cxx` і `read_operators.cxx`, хоча `ARCHITECTURE.md` досі показує лише `src/lexer.cxx`.

## 5. Публічний API та інтерфейси

Не застосовується: ця сторінка фіксує історичну організацію репозиторію, а не програмний інтерфейс.

## 6. Приклади та сценарії використання

Під час читання директив `#include` у `compiler/` звіряйте їх із фактичними шляхами файлової системи, наведеними на сторінках підсистем та у зведеному списку [Перевірені проблеми](../development/verified-issues.md).

## 7. Обмеження

Оглянуто останні 40 комітів гілки `maintk`; старіші коміти та віддалені гілки не інспектувалися.

---

**Пов’язані матеріали:** [Архітектурний огляд](overview.md) · [Система збирання](../development/build-system.md) · [Перевірені проблеми](../development/verified-issues.md)
