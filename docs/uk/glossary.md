# Двомовний технічний глосарій (EN ↔ UK)

**Мова:** Українська | [English](../en/glossary.md)

---

## 1. Призначення

Цей глосарій встановлює єдину українську та англійську термінологію для технічної документації TK Language. Ідентифікатори сирцевого коду (`SourceLoader`, `IRBuilder`, `MemoryState`, `DataFlowSolver`, `analyzeUAF`, елементи переліків, назви файлів та цілі CMake) завжди зберігають оригінальне написання і **не** перекладаються.

## 2. Основна термінологія

| Англійський термін | Український термін | Контекст TK Language / ідентифікатори |
|---|---|---|
| Abstract Syntax Tree (AST) | Абстрактне синтаксичне дерево (AST) | `Expr`, `stmt`, `program` у `compiler/tkc_frontend/ast/` |
| Allocation | Алокація / виділення пам’яті | `AllocationId`, `AllocationInfo`, `AllocationState`, `IRcode::ALLOC` |
| Allocation state | Стан алокації | `LIVE`, `FREED`, `MAYBE_FREED`, `ESCAPED`, `UNKNOWN` |
| Basic block | Базовий блок | `BasicBlock` (IR), `cfg::basic_block` (CFG) |
| Borrow model | Модель позичання (borrow) | `BorrowKind`, `BorrowInfo`, `borrowState` у `safetifier/borrow/MemoryModel/state.h` |
| Circular dependency | Циклічна залежність | Виявляється через `includeStack` у `SourceLoader::expandFile` |
| Control-flow graph (CFG) | Граф потоку керування (CFG) | `cfg::control_flow_graph`, `cfgBuild` |
| Dangling pointer | Висячий вказівник | `PointerState::DANGLING` |
| Data-flow analysis | Аналіз потоку даних (data-flow) | `dataflowAnalysis`, `DataFlowSolver` |
| Deallocation | Деалокація / звільнення пам’яті | `delExpr`, `IRcode::FREE`, `MemoryState::freeAllocation` |
| Deduplication | Дедуплікація | `importedModules` для `use` у `SourceLoader`; **не** застосовується до `inc` |
| Dereference | Розіменування | Префіксне `*p` і постфіксне `p*` (`UnaryExpr` із `tokenType::MULTIPLY`) |
| Diagnostic code | Діагностичний код | 6-символьний буквено-цифровий рядок із `diagnostic_code_gen::generate_code()` |
| Edge | Ребро (графа) | `cfg::edge`, `cfg::edge_type` (`NORMAL`, `TRUE_BRANCH`, `FALSE_BRANCH`) |
| Entry point | Точка входу | `fn int main()`, перевіряється в `analyzer::entryPoint` |
| Escape (of allocation) | Вихід за межі аналізу (escape) | `AllocationState::ESCAPED` |
| Fixed-point iteration | Ітерація до нерухомої точки | `while (!worklist.empty())` у `DataFlowSolver::solve` |
| Frontend | Фронтенд | `compiler/tkc_frontend/` (`common`, `lexer`, `parser`, `ast`) |
| Heap allocation declaration | Оголошення виділення в купі | `varDeclStmt::isHeapAllocated`, `parser::heapAllocationDeclaration` |
| Include stack | Стек включень | `includeStack` у `SourceLoader::expandFile` (`MAX_INCLUDE_DEPTH = 256`) |
| Intermediate Representation (IR) | Проміжне представлення (IR) | `compiler/tkc_ir_middleend/ir/` |
| Join / Merge | Злиття / об’єднання (станів) | `MemoryStateMerger::merge`, `mergeAllocation`, `mergePointer` |
| Lexeme | Лексема | `token::lexeme` |
| Lexer | Лексер | `class lexer` у `compiler/tkc_frontend/lexer/` |
| Lowering | Зниження (представлення) | Заплановане перетворення AST → IR (не реалізовано) |
| LValue | L-значення (lvalue) | Коректна ціль присвоєння/взяття адреси (`analyzer::isLValue`, `parser::isAssignmentTarget`) |
| May-be-null | Можливо нульовий | `PointerInfo::mayBeNull` |
| Memory model | Модель пам’яті | `MemoryState`, `AllocationInfo`, `PointerInfo` |
| Memory safety analysis | Аналіз безпеки пам’яті | Відповідальність `safetifier` |
| Middleend | Мідленд | `compiler/tkc_ir_middleend/` |
| Non-owning pointer | Вказівник без володіння | `cfg::control_flow_graph::function`, `IRBuilder::module`, `parser::tokens` |
| Ownership | Володіння | `std::unique_ptr` в AST; `AllocationInfo::owner` у `MemoryState` |
| Parser | Парсер | `class parser` у `compiler/tkc_frontend/parser/` |
| Pointee type | Тип об’єкта, на який посилається вказівник/посилання | `Type::pointeeType` |
| Postfix dereference | Постфіксне розіменування | `p*`, розпізнається в `parser::isPostfixDereference` |
| Predecessor / Successor | Попередник / наступник | `cfg::basic_block::predecessors` / `successors`, `dataflowAnalysis::getPredecessors` / `getSuccessors` |
| Reachable blocks | Досяжні блоки | `dataflowAnalysis::getReachableBlocks` (BFS) |
| Recursive descent | Рекурсивний спуск | Стратегія синтаксичного аналізу `class parser` |
| Reference | Посилання | `typeinfo::isref`, `Type::isRef`, `tokenType::ref` |
| Referent scope depth | Глибина області видимості цілі посилання | `symbol::referentScopeDepth` |
| Reverse postorder (RPO) | Зворотний постпорядок (RPO) | `dataflowAnalysis::reversePostOrder` |
| SAIR | SAIR (семантичний аналіз для IR) | *Semantic Analysis for Intermediate Representation*; розміщується в `compiler/tkc_static_analysis/safetifier/sair/` |
| Safetifier | Safetifier | Бібліотека статичного аналізу безпеки пам’яті в `compiler/tkc_static_analysis/safetifier/` |
| Scope | Область видимості | `smbTable::scopes` (`std::unordered_map<std::string, symbol>`) |
| Semantic analysis | Семантичний аналіз | Фронтенд-валідація семантики AST у `compiler/tkc_static_analysis/semantic/` |
| Source loader | Завантажувач сирцевого коду | `class SourceLoader` у `compiler/tkc_frontend/common/source/` |
| Symbol | Символ | `struct symbol`, `enum class symbolKind` |
| Symbol table | Таблиця символів | `class smbTable` |
| Terminator instruction | Термінаторна інструкція | `IRcode::JMP`, `IRcode::BR`, `IRcode::RET` |
| Token | Токен | `struct token`, `enum class tokenType` |
| Transfer function | Функція переходу (transfer function) | `dataflowAnalysis::transfer*` |
| Type compatibility | Сумісність типів | `tktype::isCompatible` |
| Umbrella header | Збірний заголовковий файл | `include/lexer.hxx`, `semantic.hxx`, `ir.hxx`, `sair.hxx` |
| Use-After-Free (UAF) | Використання після звільнення (UAF) | `analyzeUAF`, `UAFResult` |
| Worklist | Робочий список (worklist) | `cfg::worklist` (FIFO-черга + дедуплікація через `unordered_set`) |

## 3. Абревіатури

| Абревіатура | Повна форма (EN) | Пояснення (UK) |
|---|---|---|
| AST | Abstract Syntax Tree | Абстрактне синтаксичне дерево |
| BFS | Breadth-First Search | Пошук у ширину |
| CFG | Control-Flow Graph | Граф потоку керування |
| DFS | Depth-First Search | Пошук у глибину |
| EBNF | Extended Backus-Naur Form | Розширена форма Бекуса — Наура |
| IR | Intermediate Representation | Проміжне представлення |
| ODS | Object Data Structures | Об’єктні структури даних *(заплановано)* |
| RPO | Reverse Postorder | Зворотний постпорядок |
| SAIR | Semantic Analysis for Intermediate Representation | Семантичний аналіз для проміжного представлення |
| TKI | Toolchain Kit Initiative | Ініціатива набору інструментів Toolchain Kit |
| UAF | Use-After-Free | Використання пам’яті після її звільнення |
| UB | Undefined Behavior | Невизначена поведінка |

---

**Пов’язані матеріали:** [Головний індекс](index.md) · [Архітектура](architecture/index.md) · [English version](../en/glossary.md)
