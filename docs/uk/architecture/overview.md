# Архітектурний огляд

**Мова:** Українська | [English](../../en/architecture/overview.md)

---

## 1. Вступ

`tkc` організовано як модульне дерево компіляторних бібліотек C++20, розділене на чотири каталоги верхнього рівня в `compiler/`:

- `compiler/tkc_frontend/` — отримання сирцевого коду, токенізація, визначення AST, рекурсивно-низхідний парсинг.
- `compiler/tkc_static_analysis/` — семантичний аналіз на рівні AST (`semantic/`) та інфраструктура статичного аналізу безпеки пам’яті (`safetifier/`, який наразі також містить `sair/` і `borrow/`).
- `compiler/tkc_ir_middleend/` — незалежне від синтаксису проміжне представлення (`ir/`).
- `compiler/tkc_diagnostics/` — спільні типи діагностики та генерація випадкових діагностичних кодів.

## 2. Призначення та відповідальність

Архітектура спрямована на дотримання чітких меж між представленнями:

1. **Сирцевий текст → токени:** виконується `file`, `SourceLoader` і `lexer`.
2. **Токени → AST:** виконується `parser`, формуючи вузли `program`, `stmt` та `Expr`.
3. **Валідація AST:** виконується `semantic` (`analyzer`, `Type`, `symbol`, `smbTable`).
4. **Представлення IR:** виконується `tkc_ir_middleend` (`IRModule`, `IRFunction`, `BasicBlock`, `IRInstruction`, `IRBuilder`).
5. **Аналіз безпеки пам’яті:** виконується `safetifier/state` (повторно використовувана абстрактна модель пам’яті) і `safetifier/sair` (орієнтовані на IR граф CFG, розв’язувач dataflow та перевірки UAF).
6. **Діагностика:** заготовка в `tkc_diagnostics`.

## 3. Архітектура

### 3.1 Перевірений граф реалізованих компонентів

Суцільні стрілки позначають перевірені залежності `#include` або залежності на рівні типів у поточному коді. Пунктирні стрілки позначають **відсутні** етапи конвеєра, які **не** реалізовано.

```mermaid
flowchart TD
    FILE["common/file (file)"] --> SL["common/source (SourceLoader)"]
    SPOS["common/sourcepos.hxx (SourceLocation / spos)"] --> FILE
    SPOS --> LEX["lexer (lexer, token, tokenType)"]
    SPOS --> DIAG["tkc_diagnostics"]
    LEX --> SL
    LEX --> AST["ast (Expr, stmt, typeinfo, program)"]
    LEX --> PARSER["parser (parser)"]
    AST --> PARSER
    AST --> SEM["semantic (analyzer, Type, symbol, smbTable)"]
    IR["tkc_ir_middleend (IRModule, IRFunction, IRBuilder)"] --> SAIR_CFG["safetifier/sair/cfg"]
    STATE["safetifier/state (MemoryState, MemoryStateMerger)"] --> SAIR_CFG
    STATE --> BORROW["safetifier/borrow/MemoryModel/state.h (лише заголовок)"]
    IR --> SAIR_UAF["safetifier/sair/analyses/uaf (analyzeUAF)"]
    STATE --> SAIR_UAF
    SAIR_CFG --> SAIR_UAF

    SEM -. "НЕ РЕАЛІЗОВАНО: зниження AST→IR" .-> IR
    SAIR_UAF -. "НЕ РЕАЛІЗОВАНО: бекенд / кодогенерація" .-> BACKEND["Цільовий бекенд (заплановано)"]
```

### 3.2 Розмежування Safetifier і SAIR

У концептуальній архітектурі TK Language:

- **Safetifier** — це повторно використовувана бібліотека аналізу безпеки пам’яті (абстрактний стан пам’яті, злиття станів, майбутні перевірки borrow).
- **SAIR** (*Semantic Analysis for Intermediate Representation*) — це спеціалізований споживач на рівні IR, який будує CFG з `IRFunction`, запускає поширення потоків даних над `MemoryState` та перевіряє інструкції IR на коректність операцій із пам’яттю.

У **фактичній структурі репозиторію** SAIR розташований усередині `compiler/tkc_static_analysis/safetifier/sair/`, а не в `compiler/tkc_ir_middleend/`. Його код безпосередньо використовує `IRFunction`/`IRInstruction` з `ir/ir.hxx` та `MemoryState`/`MemoryStateMerger` із `safetifier/state/`.

## 4. Внутрішня реалізація

### 4.1 Незалежність представлень

TK Language підтримує **три окремі представлення типів** без автоматичної прив’язки:

| Рівень | Представлення типу | Розташування |
|---|---|---|
| AST (синтаксичний) | `struct typeinfo { token baseType; unsigned pointerDepth; bool isref; }` | `compiler/tkc_frontend/ast/exprs.hxx` |
| Семантичний | `struct Type { typekind kind; bool isPtr; bool isRef; std::shared_ptr<Type> pointeeType; }` | `compiler/tkc_static_analysis/semantic/type/type.hxx` |
| IR | `enum class IRType { VOID, I8, I16, I32, I64, F32, F64, PTR }` | `compiler/tkc_ir_middleend/ir/ir.hxx` |

Перетворення `typeinfo` → `Type` реалізоване в `analyzer::resolvetype()`. Перетворення `Type` → `IRType` **не** реалізоване, оскільки прохід зниження AST до IR наразі відсутній.

### 4.2 Модель володіння в підсистемах

| Компонент | Патерн володіння | Ризик / інваріант |
|---|---|---|
| AST (`Expr`, `stmt`, `program`) | Ексклюзивне володіння через `std::unique_ptr` (`ExprPtr`, `stmtptr`) | Безпечне знищення дерева; відсутність циклів спільного володіння |
| `parser` | `std::vector<token>* tokens` без володіння | Викликач зобов’язаний зберігати вектор токенів під час `mainparse()` |
| `Type` | Спільне володіння через `std::shared_ptr<Type> pointeeType` | Використання за значенням як незмінної структури; рекурсивні рівність і форматування |
| `IRBuilder` | `IRModule* module` без володіння | Викликач має зберігати живий `IRModule` і уникати висячих вказівників |
| `cfg::control_flow_graph` | `const IRFunction* function` без володіння | `function` та її `blocks` мають жити довше за CFG і не реалокуватися |
| `analyzeUAF` | Змінюване посилання без володіння `MemoryState& memory` | Викликач має зберігати `MemoryState`; частина методів ігнорує `this->memory` і приймає явний параметр `const MemoryState&` |
| `SourceLocation` | Глобальне посилання `inline SourceLocation& spos;` | **Дефект:** оголошено як неініціалізоване посилання; приватний конструктор забороняє інстанціювання |

## 5. Публічний API та інтерфейси

Збірні заголовкові файли у `include/` експортують чотири підсистеми:

- `include/lexer.hxx` → `lexer.hxx`, `tokens.hxx`
- `include/semantic.hxx` → `analyzer.hxx`, `type.hxx`, `smbtable.hxx`, `symbol.hxx`
- `include/ir.hxx` → `ir.hxx`, `ir_methods.hxx`
- `include/sair.hxx` → `cfg/engine/cfg.hxx`, `cfg/engine/edge.hxx`, `cfg/analysis/cfg.h`, `cfg/analysis/dataflow/solver/solver.hxx`, `analyses/uaf/uaf_methods.h`, `analyses/uaf/uaf_state.h`

Для `parser`, `ast`, `source_loader`, `safetifier/state` і `diagnostics` збірні заголовки відсутні.

## 6. Приклади та сценарії використання

Оскільки в репозиторії немає виконуваного драйвера з `main()`, підсистеми наразі викликаються безпосередньо як бібліотеки (як у `tests/test_lexer.cxx` і `tests/test_source_loader.cxx`). Точну передачу даних між етапами описано в документі [Потік даних і конвеєр](data-flow-and-pipeline.md).

## 7. Обмеження

- **Відсутній драйвер компілятора:** немає CLI-бінарника (`tkc`), який об’єднує етапи.
- **Відсутнє зниження AST→IR:** `tkc_frontend` / `semantic` та `tkc_ir_middleend` повністю роз’єднані.
- **Відсутня інтеграція діагностики:** фронтенд, семантичний аналізатор, IRBuilder і SAIR повідомляють про помилки через `std::cerr` або винятки C++, а не через `tkc_diagnostics`.
- **Відсутній бекенд:** генерації цільового коду (x86_64, ARM64) немає.
- **Розсинхронізація системи збирання:** `CMakeLists.txt` і `sair/CMakeLists.txt` містять застарілі шляхи після рефакторингу; див. [Система збирання](../development/build-system.md).

---

**Пов’язані матеріали:** [Індекс архітектури](index.md) · [Потік даних і конвеєр](data-flow-and-pipeline.md) · [Еволюція репозиторію](repository-evolution.md) · [Перевірені проблеми](../development/verified-issues.md)
