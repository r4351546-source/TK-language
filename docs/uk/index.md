# Технічна документація TK Language

**Мова:** Українська | [English](../en/index.md)

---

## 1. Вступ

Це технічна база знань для **TK Language** та її компіляторної інфраструктури **`tkc`**, призначена для розробників компілятора та контриб’юторів репозиторію.

Кожне твердження в цій документації перевірено за поточним деревом сирцевого коду C++20, заголовковими файлами, конфігурацією CMake та тестами в цьому репозиторії. Якщо старіші проєктні матеріали (`ARCHITECTURE.md`, `README.md`, `docs/examples.md`) розходяться з кодом, єдиним першоджерелом істини вважається поточна реалізація.

## 2. Карта репозиторію

| Каталог / Файл | Призначення |
|---|---|
| [`compiler/tkc_frontend/`](frontend/index.md) | Введення/виведення файлів, `SourceLocation`, `SourceLoader`, `lexer`, AST, рекурсивно-низхідний `parser` |
| [`compiler/tkc_static_analysis/semantic/`](semantic/index.md) | Семантична система типів, модель символів, `smbTable` з областями видимості, AST `analyzer` |
| [`compiler/tkc_static_analysis/safetifier/`](safetifier/index.md) | Абстрактний `MemoryState`, `MemoryStateMerger`, заготовка `borrow/` та `sair/` (CFG, dataflow, розв’язувач, UAF) |
| [`compiler/tkc_ir_middleend/`](intermediate-representation/index.md) | Модель даних IR, `IRBuilder`, `alloc_free.cxx`, структурний верифікатор |
| [`compiler/tkc_diagnostics/`](diagnostics/index.md) | Переліки діагностики (`subsystem`, `level`), `diagnostic_info`, `diagnostic_code_gen` |
| `include/` | Збірні заголовкові файли (`lexer.hxx`, `semantic.hxx`, `ir.hxx`, `sair.hxx`) |
| `cmake/` | Спільні прапорці попереджень та оптимізації GCC (`compiler_options.cmake`) |
| `tests/` | Модульні тести CTest (`test_lexer.cxx`, `test_source_loader.cxx`) і тестові фікстури |
| `CMakeLists.txt` | Коренева конфігурація CMake 3.20 / C++20 та інтерфейсна ціль `tkc_includes` |
| `eco.toml` | Метадані проєкту та декларативні прапорці стану компонентів/можливостей |

## 3. Перевірений статус реалізації

> **Важливо:** Репозиторій містить модульні основи статичних бібліотек і реалізації окремих компонентів. У ньому наразі **немає** виконуваного драйвера компілятора, проходу зниження AST до IR, бекенду генерації коду, завершеного аналізатора витоків пам’яті чи підключеного наскрізного конвеєра компіляції.

| Підсистема / Компонент | Перевірений статус | Примітки |
|---|---|---|
| Фронтенд — Common (`file`, `sourcepos.hxx`) | Реалізовано (з дефектом) | `inline SourceLocation& spos;` є оголошенням посилання без ініціалізації |
| Фронтенд — `SourceLoader` | Реалізовано (з дефектом) | Розгортання `inc`/`use`; неекранований шлях Windows у `standardLibraryRoot()` |
| Фронтенд — `lexer` | Реалізовано | Сканує ключові слова, ідентифікатори, числа, рядки, символи, оператори, коментарі `//`; `mut` токенізується, але не парситься |
| Фронтенд — AST (`exprs.hxx`, `stmts.hxx`) | Реалізовано | Ієрархії `Expr` і `stmt` із володінням через `std::unique_ptr` |
| Фронтенд — `parser` | Реалізовано (з дефектом) | `isHeapAllocationDeclaration()` оголошено та викликано, але не визначено |
| Семантика — Система типів (`type.hxx`, `type.cxx`) | Реалізовано | Рекурсивний `Type` з `isPtr`, `isRef`, `pointeeType` та `tktype::isCompatible` |
| Семантика — Символи та області видимості (`symbol.*`, `smb.*`) | Реалізовано | Стек хеш-мап; відстежує `scopeDepth` і `referentScopeDepth` |
| Семантика — `analyzer` | Реалізовано (з дефектами) | Перевіряє оголошення, вирази, інструкції, `main`, шляхи повернення; логічні помилки в гілці посилань `analyzeVariable` |
| IR — Модель даних (`ir.hxx`) | Реалізовано | `IRModule`, `IRFunction`, `BasicBlock`, `IRInstruction`, `IRValue`, `IRType`, `IRConst` |
| IR — `IRBuilder` (`ir.cxx`, `alloc_free.cxx`) | Реалізовано (з дефектами) | `verifyBlock` відхиляє `ALLOC`/`FREE`; недосяжний `switch` для `ALLOC`/`FREE` усередині `if (RET)` у `verifyFunction` |
| Safetifier — `MemoryState` (`state/`) | Реалізовано | Монотонний `AllocationId`, таблиці алокацій і вказівників, `freeAllocation`, `getPointerState` |
| Safetifier — `MemoryStateMerger` | Реалізовано | Об’єднання станів алокацій і вказівників, перевантаження з `std::optional` |
| Safetifier — Borrow (`borrow/MemoryModel/state.h`) | Лише заготовка заголовка | Визначає `BorrowKind`, `BorrowInfo`, `borrowState`, `state`; не підключено в CMake |
| Safetifier — SAIR CFG (`sair/cfg/`) | Реалізовано (з дефектами збирання) | Застарілі шляхи в `sair/CMakeLists.txt`; помилковий `#include`; дубльовані `inline`-визначення `worklist` |
| Safetifier — SAIR Dataflow і розв’язувач | Реалізовано (з дефектами збирання) | BFS-досяжність, RPO, функції `transfer*`, ітеративний `DataFlowSolver` із worklist |
| Safetifier — SAIR UAF (`sair/analyses/uaf/`) | Частково (з дефектами) | Помилки дужок/fallthrough у `STORE`, `CALL` і `analyzeCall`; аналізатора витоків немає |
| Діагностика (`tkc_diagnostics/`) | Початкова основа | Переліки, структури, `generate_code()` (відсутній `return` при колізії); `throw_diagnostic` не визначено |
| Limits, Temp, ODS | Лише заплановано | Описано в `README.md` і `docs/examples.md`; реалізація в `compiler/` відсутня |
| Бекенд / генерація коду | Лише заплановано | У репозиторії відсутній |

## 4. Навігація

### Підсистеми

- [Архітектура](architecture/index.md) — Цільова та фактична архітектура, межі модулів, потік даних, еволюція репозиторію
- [Довідник мови](language/index.md) — Перевірена граматика EBNF, реалізований синтаксис, типи, модель пам’яті та порівняння із запланованими можливостями
- [Фронтенд](frontend/index.md) — Робота з файлами, `SourceLocation`, `SourceLoader`, `lexer`, AST і `parser`
- [Семантичний аналіз](semantic/index.md) — Система типів, таблиця символів, області видимості, `analyzer`, вирази, інструкції та змінні
- [Проміжне представлення (IR)](intermediate-representation/index.md) — Модель даних IR, `IRBuilder` і верифікація IR
- [Safetifier і SAIR](safetifier/index.md) — Повторно використовувана модель пам’яті, злиття станів, заготовка borrow, рушій CFG, розв’язувач dataflow та аналіз UAF
- [Діагностика](diagnostics/index.md) — Таксономія діагностики та генератор кодів
- [Розробка, збирання й тестування](development/index.md) — Цілі CMake, опції компілятора, набір тестів CTest і зведений реєстр перевірених проблем

### Довідкові матеріали

- [Двомовний глосарій (EN ↔ UK)](glossary.md)
- [Зведений каталог перевірених проблем](development/verified-issues.md)
- [Концептуальні приклади мови (`docs/examples.md`)](../examples.md) *(примітка: містить заплановані концепції)*

## 5. Методологія перевірки

Усі сторінки документації звірено безпосередньо з файлами `.hxx`, `.h`, `.cxx`, `.cpp`, `CMakeLists.txt` і тестами репозиторію. Успішне збирання чи проходження тестів **не** стверджується без фактичного запуску; натомість дефекти компіляції та логіки, видимі при аналізі сирцевого коду, явно задокументовано з посиланням на файли й ідентифікатори.

---

**Пов’язані матеріали:** [Архітектура](architecture/index.md) · [Глосарій](glossary.md) · [English version](../en/index.md)
