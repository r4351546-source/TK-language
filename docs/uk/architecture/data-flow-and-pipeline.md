# Потік даних і конвеєр

**Мова:** Українська | [English](../../en/architecture/data-flow-and-pipeline.md)

---

## 1. Вступ

Оскільки `tkc` ще не містить виконуваного драйвера, для розуміння зв’язків між підсистемами потрібно простежити точні вхідні та вихідні типи C++ на кожній межі.

## 2. Призначення та відповідальність

Ця сторінка визначає:

1. Які ланцюжки викликів наразі сумісні за типами.
2. Які збірні заголовкові файли існують у каталозі `include/`.
3. Де саме є розриви інтеграції, які не дозволяють побудувати повний конвеєр компіляції.

## 3. Архітектура

### 3.1 Наявні підконвеєри, які можна з’єднати

У репозиторії існують два незалежні підконвеєри:

```mermaid
flowchart LR
    subgraph P1["Підконвеєр 1: Фронтенд + Семантика (AST)"]
        direction LR
        PATH["std::filesystem::path"] --> SL["SourceLoader::load()"]
        SL --> TOK["std::vector&lt;token&gt; (кінцевий eof)"]
        TOK --> PAR["parser::mainparse()"]
        PAR --> PROG["program (AST)"]
        PROG --> SEM["analyzer::mainanalyzer()"]
        SEM --> BOOL["bool (помилки -> std::cerr)"]
    end

    subgraph P2["Підконвеєр 2: IR + SAIR (CFG / Dataflow / UAF)"]
        direction LR
        MOD["IRModule"] --> IRB["IRBuilder"]
        IRB --> FN["IRFunction"]
        FN --> CFGB["cfgBuild::build()"]
        CFGB --> CFG["cfg::control_flow_graph"]
        CFG --> SOL["DataFlowSolver::solve()"]
        SOL --> MS["MemoryState на блок"]
        MS --> UAF["analyzeUAF"]
        UAF --> URES["UAFResult"]
    end

    P1 -. "ПРОГАЛИНА: немає зниження AST→IR" .-> P2
```

## 4. Внутрішня реалізація

### 4.1 Контракти даних на кожному етапі

| Етап | Точка входу | Вхід | Вихід | Механізм помилок |
|---|---|---|---|---|
| Робота з файлами | `file::readFile(const std::string&)` | Шлях до файлу (`.tk` / `.tkl`) | `std::string` (сирі байти) | Кидає `std::runtime_error` |
| Завантаження джерел | `SourceLoader::load(const Path&)` | Початковий `std::filesystem::path` | `std::vector<token>` з єдиним кінцевим `tokenType::eof` | Кидає `std::runtime_error` |
| Токенізація | `lexer::mainlexer(const std::string&)` | Сирцевий текст | `std::vector<token>` з кінцевим `tokenType::eof` | Повертає токени `tokenType::invalid` |
| Парсинг | `parser::mainparse()` | `std::vector<token>*` без володіння, що закінчується на `eof` | `program` (`std::vector<stmtptr>`) | Кидає `std::invalid_argument` / `std::runtime_error` |
| Семантична перевірка | `analyzer::mainanalyzer(const program&)` | `const program&` | `bool` | Пише в `std::cerr` і збільшує `errorCount` |
| Побудова IR | Методи `IRBuilder` | `IRModule&` + типізовані `IRValue` | Змінює `IRModule` на місці | Кидає `std::invalid_argument`, `std::logic_error`, `std::runtime_error`, `std::out_of_range`, `std::overflow_error`, `std::length_error` |
| Верифікація IR | `IRBuilder::verifyModule()` | Прив’язаний `IRModule` | `bool` | Повертає `false` на першому порушенні |
| Побудова CFG | `cfgBuild::build(const IRFunction*)` | `const IRFunction*` без володіння | `cfg::control_flow_graph` | Кидає `std::invalid_argument`, `std::logic_error`, `std::out_of_range`, `std::overflow_error` |
| Розв’язання dataflow | `DataFlowSolver::solve(graph, initialState)` | Змінюваний CFG + початковий `MemoryState` | Заповнює `graph.analysis.blocks[id].{in,out}` | Кидає `std::logic_error`, `std::out_of_range` |
| Перевірка UAF | Методи `analyzeUAF` | `VariableId` / `IRInstruction` + `MemoryState` | `bool`, `std::optional<AllocationId>`, `UAFResult`, `std::vector<UAFResult>` | Повертає `UAFResult::UNKNOWN` або `false` |

### 4.2 Прогалина зіставлення ідентифікаторів у SAIR

`DataFlowSolver` і `dataflowAnalysis::transferInstruction` використовують `IRValue::id` (`uint64_t`) безпосередньо як `VariableId` (`uint64_t`) у `MemoryState::pointers`, а `ALLOC` записує `allocation.owner = instruction.result->id`. Оскільки проходу зниження до IR немає, жоден компонент не визначає єдине правило зіставлення SSA-значень, комірок пам’яті та змінних сирцевого коду, а `STORE` / `LOAD` **не** моделюють вміст пам’яті в купі чи на стеку (див. [Dataflow і розв’язувач](../safetifier/sair/dataflow-and-solver.md)).

## 5. Публічний API та інтерфейси

Збірні заголовкові файли у `include/`:

| Заголовок | Включені внутрішні заголовки |
|---|---|
| `include/lexer.hxx` | `compiler/tkc_frontend/lexer/lexer.hxx`, `tokens.hxx` |
| `include/semantic.hxx` | `analyzer/analyzer.hxx`, `type/type.hxx`, `symboltable/smbtable.hxx`, `symbol/symbol.hxx` |
| `include/ir.hxx` | `compiler/tkc_ir_middleend/ir/ir.hxx`, `ir_methods.hxx` |
| `include/sair.hxx` | `cfg/engine/cfg.hxx`, `cfg/engine/edge.hxx`, `cfg/analysis/cfg.h`, `cfg/analysis/dataflow/solver/solver.hxx`, `analyses/uaf/uaf_methods.h`, `analyses/uaf/uaf_state.h` |

Зверніть увагу: шляхи в `include/*.hxx` відносні до кореня репозиторію, тоді як внутрішні директиви `#include` у `compiler/` розраховують на підкаталоги, перелічені в `tkc_includes` (див. [Система збирання](../development/build-system.md)).

## 6. Приклади та сценарії використання

Концептуальна послідовність викликів відповідно до перевірених сигнатур:

```cpp
// Підконвеєр 1 (зауважте: заблокований дефектами компіляції/лінкування з verified-issues.md)
SourceLoader loader;
std::vector<token> tokens = loader.load("main.tk");
parser p(&tokens);
program ast = p.mainparse();
analyzer sem;
bool ok = sem.mainanalyzer(ast);

// Підконвеєр 2 (зауважте: заблокований дефектами CMake/include/worklist/verifyBlock)
IRModule mod;
IRBuilder builder(mod);
IRFunction* fn = builder.createFunction("main");
fn->returnType = IRType::I32;
IRValue size = builder.emitconst(int64_t{8}, IRType::I64);
IRValue ptr  = builder.emitAlloc(size);
builder.emitFree(ptr);
builder.emitReturn(builder.emitconst(int32_t{0}, IRType::I32));

cfgBuild cfgBuilder;
cfg::control_flow_graph graph = cfgBuilder.build(fn);
DataFlowSolver solver;
solver.solve(graph, MemoryState{});
```

## 7. Обмеження

- **Немає єдиного типу `Result` або шини помилок:** кожна підсистема незалежно кидає винятки, пише в `std::cerr` або повертає `bool`/`UNKNOWN`.
- **Немає мосту `AST → IR`:** `program` не може бути перетворений на `IRModule`.
- **Немає генератора `UAFDiagnostic`:** `UAFDiagnostic` і `FreeInfo` оголошені в `uaf_state.h`, але ніде не створюються.
- **Немає драйвера чи CLI:** функція `main()` відсутня поза межами `tests/`.

---

**Пов’язані матеріали:** [Архітектурний огляд](overview.md) · [SourceLoader](../frontend/source-loader.md) · [IRBuilder](../intermediate-representation/ir-builder.md) · [Індекс SAIR](../safetifier/sair/index.md) · [Перевірені проблеми](../development/verified-issues.md)
