# SAIR — Семантичний аналіз для проміжного представлення

**Мова:** Українська | [English](../../../en/safetifier/sair/index.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_static_analysis/safetifier/sair/`  
**Збірний заголовок:** `include/sair.hxx`  
**Цілі CMake:** `tkc_sftr_sair`, `tkc_sftr_uaf_analysis`

**SAIR** (*Semantic Analysis for Intermediate Representation*) — це споживач статичного аналізу пам’яті на рівні IR, побудований поверх повторно використовуваної моделі пам’яті **Safetifier** (`MemoryState`, `MemoryStateMerger`) та структур `IRFunction` / `IRInstruction` з **IR Middleend**.

## 2. Концептуальна роль проти перевіреної реалізації

| Аспект | Концептуальна роль | Перевірений статус у репозиторії |
|---|---|---|
| Відокремлення від фронтенд-семантики | Перевіряє семантику/безпеку пам’яті IR окремо від AST `semantic::analyzer` | Підтверджено: працює виключно з `IRFunction`/`IRInstruction`, без залежності від AST |
| Повторне використання Safetifier | Споживає `MemoryState` і `MemoryStateMerger` замість дублювання моделі пам’яті | Підтверджено: підключає `safetifier/state/memory_state.h` і `memory_state_merging.h` |
| Побудова CFG і запити до графа | Будує CFG з `IRFunction`, обчислює попередників/наступників/досяжність/RPO | Реалізовано (`cfgBuild`, `dataflowAnalysis`), **заблоковано застарілими шляхами та дублями `worklist`** |
| Ітеративне поширення dataflow | Поширює `MemoryState` через CFG за функціями переходу | Реалізовано (`DataFlowSolver`, `transfer*`), **спрощені `LOAD`/`CALL`/`STORE`** |
| Аналіз Use-After-Free / Double-Free | Виявляє UAF і double-free на операціях IR | Частково (`analyzeUAF`), **містить перевірені помилки дужок/fallthrough** |
| Аналізатор витоків пам’яті | Виявляє алокації у стані `LIVE` у вихідних блоках | **Не реалізовано** (згадано лише в коментарях/документації) |
| Єдиний драйвер проходу SAIR | Запускає CFG → Solver → UAF → діагностику над `IRModule` | **Не реалізовано** |

## 3. Документи цього розділу

| Документ | Основні файли |
|---|---|
| [Рушій CFG і побудовник](cfg-engine-and-builder.md) | `cfg/engine/{cfg.hxx, edge.hxx}`, `cfg/analysis/{cfg.h, cfg.cpp}` |
| [Dataflow і розв’язувач](dataflow-and-solver.md) | `cfg/analysis/dataflow/{dataflow.cxx, dataflowstate.cxx, transferFunctions.cxx, solver/solver.{hxx,cxx}}` |
| [Аналіз UAF](uaf-analysis.md) | `analyses/uaf/{uaf_state.h, uaf_methods.h, uaf.cpp}` |

## 4. Перевірені прогалини збирання у `sair/`

1. **Застарілі шляхи в `sair/CMakeLists.txt`:** вказано `analysis/cfg.cpp` і `analysis/dataflow/...` замість `cfg/analysis/cfg.cpp` і `cfg/analysis/dataflow/...`.
2. **Відсутній підкаталог у `sair/CMakeLists.txt`:** не викликається `add_subdirectory(analyses)`, тому ціль `tkc_sftr_uaf_analysis` не підключається до кореневого збирання.
3. **Застарілі директиви `#include`:** `cfg.cpp`, `dataflow.cxx`, `dataflowstate.cxx`, `transferFunctions.cxx` і `solver.cxx` підключають `"safetifier/cfg/analysis/..."` замість `"safetifier/sair/cfg/analysis/..."`.
4. **Дубльовані `inline`-визначення:** `cfg/engine/cfg.hxx` двічі ідентично визначає `cfg::worklist::push` та `cfg::worklist::empty`.
5. **Циклічний `#include`:** `cfg/engine/cfg.hxx` включає `"edge.hxx"`, а `edge.hxx` включає `"cfg.hxx"` (пом’якшено `#pragma once`, але порядок включення крихкий).

---

**Пов’язані матеріали:** [Індекс Safetifier](../index.md) · [Модель стану пам’яті](../memory-state.md) · [Модель даних IR](../../intermediate-representation/ir-data-model.md) · [Перевірені проблеми](../../development/verified-issues.md)
