# Зведений каталог перевірених проблем

**Мова:** Українська | [English](../../en/development/verified-issues.md)

---

## 1. Вступ

Цей каталог об’єднує **всі дефекти, підтверджені безпосереднім читанням сирцевого коду** під час аудиту документації. Згідно з обмеженнями завдання, **жоден файл реалізації не змінювався**.

## 2. Блокери конфігурації, компіляції та лінкування

| ID | Розташування | Проблема |
|---|---|---|
| B-01 | `CMakeLists.txt` | Вказано `compiler/tkc_frontend/common/getSource` замість `common/source`; відсутній корінь репозиторію для `include/*.hxx` |
| B-02 | `safetifier/CMakeLists.txt` і `safetifier/sair/CMakeLists.txt` | Дубльоване ім’я цілі CMake `tkc_sftr_sair` |
| B-03 | `safetifier/sair/CMakeLists.txt` | Застарілі шляхи (`analysis/...` замість `cfg/analysis/...`) та відсутній `add_subdirectory(analyses)` |
| B-04 | `sair/cfg/analysis/cfg.cpp`, `dataflow.cxx`, `dataflowstate.cxx`, `transferFunctions.cxx`, `solver.cxx` | Застарілий `#include "safetifier/cfg/analysis/..."` замість `"safetifier/sair/cfg/analysis/..."` |
| B-05 | `compiler/tkc_frontend/common/sourcepos.hxx` | `inline SourceLocation& spos;` без ініціалізатора; конструктор `SourceLocation()` приватний |
| B-06 | `compiler/tkc_frontend/parser/parser.hxx` і `src/parser.cxx` | `parser::isHeapAllocationDeclaration() const` оголошено й викликано, але не визначено |
| B-07 | `safetifier/sair/cfg/engine/cfg.hxx` | Дубльовані ідентичні `inline`-визначення `cfg::worklist::push` і `cfg::worklist::empty` |
| B-08 | `compiler/tkc_diagnostics/diagnostics_definitions.hxx` | `diagnostic_info` містить некопійований `SourceLocation` за значенням; `diagnostics::throw_diagnostic` не визначено |
| B-09 | `semantic/symbol/symbol.hxx`, `semantic/analyzer/analyzer.hxx`, `tests/test_source_loader.cxx` | Розбіжності регістру в `#include` (`../Type/type.hxx`, `Type/type.hxx`, `Source/source_loader.hxx`) |
| B-10 | `sair/cfg/engine/cfg.hxx`, `cfg.cpp`, `uaf_methods.h` | Відсутні явні стандартні заголовки (`<vector>`, `<limits>`) |

## 3. Дефекти логіки та коректності

| ID | Розташування | Проблема |
|---|---|---|
| L-01 | `common/source/source_loader.cxx` | `standardLibraryRoot()` на Windows містить неекрановані зворотні слеші: `Path("C:\TKlang\tklib\stdlib")` |
| L-02 | `diagnostics/src/diagnostic_code_generator.cxx` | При колізії рекурсивний виклик `generate_code()` ігнорує результат; `static std::vector` у заголовку створює копію на кожну одиницю трансляції |
| L-03 | `semantic/analyzer/variables.cxx` | Перевірка часу життя посилання (`targetLifetime > symbols.currentScopeDepth()`) розміщена всередині `if (!isLValue(*variable.initializer))` |
| L-04 | `semantic/analyzer/expressions.cxx` | `newExpr` відхиляє `ptr void` (немає `!allocatedType.isPtr`); перевірка не-посилального аргументу `callExpr` не викликає `valueType()` |
| L-05 | `semantic/analyzer/statements.cxx` | `returnstmt` перевіряє `currentReturnType.kind == typekind::VOID` замість `isVoid(currentReturnType)`, ламаючи `return` у функціях `ptr void`; повернення глобального `int` як `int&` відхиляється |
| L-06 | `semantic/type/type.cxx` | `tktype::isCompatible(INVALID, INVALID)` повертає `true` |
| L-07 | `ir/ir.cxx` | `verifyBlock()` не має `case IRcode::ALLOC:`/`FREE:` і відхиляє всі блоки з купою; `verifyFunction()` вкладає `switch` для `ALLOC`/`FREE` у `if (instruction.opcode == IRcode::RET)` (мертвий код) |
| L-08 | `safetifier/state/src/pointer.cpp` | `getPointerState()` пропускає `case AllocationState::UNKNOWN:` (`{LIVE, UNKNOWN}` → `VALID`); `DANGLING` перевіряється до `mayBeNull` |
| L-09 | `safetifier/state/src/memory_state_merging.cpp` | `mergeAllocation(UNKNOWN, LIVE)` дає `MAYBE_FREED`; `(nullopt, nullopt)` лишає `id` неініціалізованим; односторонні ключі копіюються без змін; можливі колізії `AllocationId` між гілками |
| L-10 | `safetifier/sair/cfg/analysis/dataflow/solver/solver.cxx` | `oldOut` бере `MemoryState{}`, пропускаючи `setExitState` для порожніх блоків; `ALLOC` у циклах нескінченно нарощує `nextAllocationId` |
| L-11 | `safetifier/sair/analyses/uaf/uaf.cpp` | Помилкові `{` у `STORE` (UB для валідного `STORE`) і `CALL` (завжди `SAFE`); fallthrough у `switch` у `analyzeCall` |
| L-12 | `safetifier/sair/analyses/uaf/uaf_methods.h` і `uaf.cpp` | `getAllocationState(AllocationId id)` насправді трактує параметр як `VariableId` |
| L-13 | `tests/fixtures/source_loader/main.tk` | `//start;`, `//middle;`, `//end;` закоментовані, що суперечить `tests/test_source_loader.cxx` |

## 4. Невикористовувані / незавершені заготовки

- `tokenType::mut` (токенізується, але не парситься й не перевіряється)
- `VariableExpr::target` (ніде не читається й не записується)
- `analyzer::insideFunction`, `analyzer::loopDepth` (не читаються)
- `IRBuilder::nextBlockID` (не використовується)
- `dataflowAnalysis::transferAllocation`, `transferDeallocation`, `transferAssignment`, `transferPointerAssignment`, `transferReference` (не викликаються з `transferInstruction`)
- `safetifier/borrow/MemoryModel/state.h` (поза CMake, без реалізації)
- `FreeInfo`, `UAFDiagnostic`, `analyzeUAF::messtype` (не використовуються)
- `cmake/compiler_options.cmake` `set_compiler_options()` (ніде не викликається)
- `compiler/tkc_frontend/CMakeLists.txt` (порожня ціль, не підключена кореневим CMake)
- `compiler/tkc_diagnostics/` (ніде не викликається)

## 5. Розбіжності документації та метаданих

- `eco.toml` вказує `branch = "stabletk"` і `ci = true` (локальна гілка `.git/HEAD` — `maintk`; каталог `.github/` відсутній локально).
- `ARCHITECTURE.md` досі показує лише `src/lexer.cxx` і старі назви підкаталогів `docs/` (`docs/ast/`, `docs/ir/` тощо).
- `docs/examples.md` і `README.md` описують заплановані концепції (`Limits`, `Temp`, `ODS`, `stat`, `++`), відсутні у `compiler/`.
- Коментар у `source_loader.cxx` згадує `binaries/ios.tk`, хоча код завантажує `<stdlib>/<name>.tk`.

---

**Пов’язані матеріали:** [Індекс розробки](index.md) · [Система збирання](build-system.md) · [Тестування](testing.md) · [Головний індекс](../index.md)
