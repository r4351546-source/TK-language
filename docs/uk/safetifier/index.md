# Safetifier (`compiler/tkc_static_analysis/safetifier/`)

**Мова:** Українська | [English](../../en/safetifier/index.md)

---

## 1. Призначення

**Safetifier** — це повторно використовувана бібліотека статичного аналізу безпеки пам’яті TK Language. Вона надає:

- Абстрактну модель стану алокацій і вказівників (`state/`).
- Об’єднання станів між гілками потоку керування (`MemoryStateMerger`).
- Початкову заголовкову заготовку моделі позичання (`borrow/`).
- **SAIR** (`sair/`) — IR-орієнтованого споживача, що будує CFG з `IRFunction`, виконує аналіз потоку даних над `MemoryState` та перевіряє інструкції на Use-After-Free і Double-Free.

> **Архітектурне розмежування:** **Safetifier** — це повторно використовувана бібліотека аналізу безпеки пам’яті (`state/`, майбутній `borrow/`); **SAIR** (*Semantic Analysis for Intermediate Representation*) — це споживач рівня IR, який повторно використовує `MemoryState` та `MemoryStateMerger`, не дублюючи модель пам’яті. У поточному дереві файлів каталог `sair/` фізично вкладений у `compiler/tkc_static_analysis/safetifier/sair/`.

## 2. Документи цього розділу

| Документ | Зміст | Ціль CMake |
|---|---|---|
| [Модель стану пам’яті](memory-state.md) | `AllocationId`, `VariableId`, `FreeResult`, `AllocationState`, `PointerState`, `AllocationInfo`, `PointerInfo`, `MemoryState` | `tkc_sftr_state` |
| [Злиття станів пам’яті](memory-state-merging.md) | Решітка злиття `MemoryStateMerger` та перевантаження з `std::optional` | `tkc_sftr_state` |
| [Модель позичання (заготовка)](borrow-model.md) | `borrow/MemoryModel/state.h` (`BorrowKind`, `BorrowInfo`, `borrowState`, `state`) | Немає в CMake |
| [SAIR — Огляд](sair/index.md) | Роль SAIR, фактичні межі реалізації, збірний заголовок `include/sair.hxx`, дефекти збирання | `tkc_sftr_sair` |
| [SAIR — Рушій CFG і побудовник](sair/cfg-engine-and-builder.md) | `cfg::*`, `edge`, `worklist`, `cfgBuild` | `tkc_sftr_sair` |
| [SAIR — Dataflow і розв’язувач](sair/dataflow-and-solver.md) | `dataflowAnalysis`, досяжність/RPO, функції переходу, `DataFlowSolver` | `tkc_sftr_sair` |
| [SAIR — Аналіз UAF](sair/uaf-analysis.md) | `UAFResult`, `FreeInfo`, `UAFDiagnostic`, `analyzeUAF` | `tkc_sftr_uaf_analysis` |

## 3. Загальна архітектура

```mermaid
flowchart TD
    STATE["safetifier/state\n(MemoryState, MemoryStateMerger)"] --> SAIR_CFG["safetifier/sair/cfg\n(CFG + Dataflow + DataFlowSolver)"]
    STATE --> SAIR_UAF["safetifier/sair/analyses/uaf\n(analyzeUAF)"]
    STATE --> BORROW["safetifier/borrow/MemoryModel/state.h\n(лише заготовка заголовка)"]
    IR["tkc_ir_middleend\n(IRFunction, IRInstruction)"] --> SAIR_CFG
    IR --> SAIR_UAF
```

---

**Пов’язані матеріали:** [Головний індекс](../index.md) · [Індекс IR](../intermediate-representation/index.md) · [Індекс SAIR](sair/index.md) · [Перевірені проблеми](../development/verified-issues.md)
