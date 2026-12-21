# Проміжне представлення (`compiler/tkc_ir_middleend/`)

**Мова:** Українська | [English](../../en/intermediate-representation/index.md)

---

## 1. Призначення

`tkc_ir_middleend` визначає незалежне від синтаксису базово-блокове IR із явно типізованими значеннями (`IRValue`), термінаторами потоку керування (`JMP`, `BR`, `RET`), явними операціями пам’яті/купи (`LOAD`, `STORE`, `ALLOC`, `FREE`), конструктором `IRBuilder` та структурною верифікацією.

Воно **не** залежить від `tkc_frontend` чи `tkc_static_analysis/semantic`. Його споживає `safetifier/sair/`.

## 2. Документи цього розділу

| Документ | Основні файли |
|---|---|
| [Модель даних IR](ir-data-model.md) | `ir/ir.hxx` |
| [IRBuilder](ir-builder.md) | `ir/ir_methods.hxx`, `ir/ir.cxx`, `ir/alloc_free.cxx` |
| [Верифікація IR](ir-verification.md) | `verifyBlock`, `verifyFunction`, `verifyModule` в `ir/ir.cxx` |

**Ціль CMake:** `tkc_ir`  
**Збірний заголовок:** `include/ir.hxx`

---

**Пов’язані матеріали:** [Головний індекс](../index.md) · [Архітектура](../architecture/index.md) · [Індекс SAIR](../safetifier/sair/index.md)
