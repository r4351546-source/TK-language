# SAIR — Рушій CFG і побудовник

**Мова:** Українська | [English](../../../en/safetifier/sair/cfg-engine-and-builder.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_static_analysis/safetifier/sair/cfg/engine/{cfg.hxx, edge.hxx}` та `cfg/analysis/{cfg.h, cfg.cpp}`  
**Ціль CMake:** `tkc_sftr_sair`

Підсистема CFG обгортає `IRFunction` у явний орієнтований граф базових блоків і типізованих ребер (`NORMAL`, `TRUE_BRANCH`, `FALSE_BRANCH`), прикріплюючи до кожного блоку опціональні слоти `in`/`out` типу `MemoryState`.

## 2. Призначення та відповідальність

- Визначити структури CFG, типи ребер, стан аналізу блоків і FIFO-чергу `cfg::worklist` із дедуплікацією.
- Побудувати вершини та ребра CFG безпосередньо з термінаторних інструкцій IR (`JMP`, `BR`, `RET`).
- Перевіряти інваріанти цілісності графа через винятки.

## 3. Архітектура

```mermaid
classDiagram
    class control_flow_graph {
        +const IRFunction* function
        +blockId entry
        +vector~basic_block~ blocks
        +vector~edge~ edges
        +analysis_state analysis
    }
    class basic_block {
        +blockId id
        +vector~edgeId~ predecessors
        +vector~edgeId~ successors
    }
    class edge {
        +edgeId id
        +blockId from
        +blockId to
        +edge_type type
    }
    class analysis_state {
        +unordered_map~blockId, block_memory_state~ blocks
    }
    class block_memory_state {
        +optional~MemoryState~ in
        +optional~MemoryState~ out
    }
    control_flow_graph *-- basic_block
    control_flow_graph *-- edge
    control_flow_graph *-- analysis_state
    analysis_state *-- block_memory_state
```

## 4. Внутрішня реалізація

### 4.1 Основні типи (`namespace cfg`)

- `blockId = uint32_t`, `edgeId = uint32_t`.
- `enum class edge_type { NORMAL, TRUE_BRANCH, FALSE_BRANCH }`.
- `struct worklist`: `std::queue<blockId> queue` + `std::unordered_set<blockId> inQueue`.
  - `push(id)`: додає блок лише якщо `inQueue.insert(id).second == true` (дедуплікація за $O(1)$ у середньому).
  - `pop()`: кидає `std::runtime_error("Worklist is empty")`, якщо черга порожня; видаляє елемент із черги та `inQueue`.
  - `empty() const`: повертає `queue.empty()`.
  - **Перевірений дефект компіляції:** `cfg/engine/cfg.hxx` двічі ідентично визначає `push` та `empty` (рядки 64–81: `push` на рядках 64 і 73; `empty` на рядках 69 і 79), що спричиняє помилку повторного визначення.

### 4.2 `cfgBuild::build(const IRFunction* function)` (`cfg/analysis/cfg.cpp`)

1. Відхиляє `function == nullptr` (`std::invalid_argument`).
2. Відхиляє `function->blocks.empty()` (`std::logic_error`).
3. Відхиляє `function->blocks.size() > UINT32_MAX` (`std::overflow_error`).
4. Встановлює `graph.function = function`, `graph.entry = 0`.
5. Створює `function->blocks.size()` блоків із послідовними ID `0..n-1`.
6. Викликає `buildEdges(graph)` і повертає `graph`.

### 4.3 `cfgBuild::buildEdges(graph)` і `addEdge(graph, from, to, type)`

1. Очищає `graph.edges`, `predecessors` та `successors` усіх блоків.
2. Для кожного IR-блоку `i`:
   - Перевіряє `graph.blocks[i].id == i` і непорожність `instructions`.
   - Аналізує `terminator = irBlock.instructions.back()`:
     - `IRcode::JMP`: вимагає `targets.size() == 1`; додає ребро `NORMAL` до `targets[0]`.
     - `IRcode::BR`: вимагає `targets.size() == 2`; додає `TRUE_BRANCH` до `targets[0]` і `FALSE_BRANCH` до `targets[1]`.
     - `IRcode::RET`: не створює вихідних ребер.
     - Інше: кидає `std::logic_error("CFG: BasicBlock has no valid terminator")`.
3. `addEdge`: перевіряє межі, дедуплікує лінійним скануванням `(from, to, type)`, перевіряє переповнення `edgeId`, додає ребро та його ID до списків обох блоків.

**Складність:** побудова ребер у найгіршому випадку $O(B + E^2)$ через лінійну перевірку дублікатів у `addEdge` (зазвичай $E \le 2B$).

## 5. Публічний API та інтерфейси

| Символ | Заголовок | Призначення |
|---|---|---|
| `cfg::blockId`, `cfg::edgeId`, `cfg::edge_type`, `cfg::edge` | `edge.hxx` | Псевдоніми ID та структура ребра |
| `cfg::block_memory_state`, `cfg::analysis_state`, `cfg::basic_block`, `cfg::control_flow_graph`, `cfg::worklist` | `cfg.hxx` | Структури графа та розв’язувача |
| `cfgBuild::addEdge`, `cfgBuild::buildEdges`, `cfgBuild::build` | `cfg.h` | Побудова CFG |

## 6. Приклади та сценарії використання

```cpp
cfgBuild builder;
cfg::control_flow_graph graph = builder.build(irFunction);
// irFunction має жити довше за graph і не переміщуватися/реалоковуватися
```

## 7. Обмеження

- **Дубльовані `inline`-визначення** `cfg::worklist::push` та `cfg::worklist::empty` у `cfg/engine/cfg.hxx`.
- **Застарілий `#include` у `cfg.cpp`:** `"safetifier/cfg/analysis/cfg.h"` замість `"safetifier/sair/cfg/analysis/cfg.h"`.
- **Відсутні явні `#include <vector>` і `<limits>`** у `cfg.hxx` і `cfg.cpp`.
- **Циклічний `#include` між `cfg.hxx` і `edge.hxx`.**
- **Неволодіючий `IRFunction*`:** викликач зобов’язаний забезпечувати стабільність `IRFunction`.
- **Недосяжні блоки залишаються у `graph.blocks`** (але `DataFlowSolver` ініціалізує лише досяжні з `entry`).

---

**Пов’язані матеріали:** [Індекс SAIR](index.md) · [Dataflow і розв’язувач](dataflow-and-solver.md) · [Модель даних IR](../../intermediate-representation/ir-data-model.md) · [Перевірені проблеми](../../development/verified-issues.md)
