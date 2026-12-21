# Діагностика (`compiler/tkc_diagnostics/`)

**Мова:** Українська | [English](../../en/diagnostics/index.md)

---

## 1. Призначення

`tkc_diagnostics` надає початкові переліки таксономії діагностики (`subsystem`, `level`), структуру `diagnostic_info`, не реалізоване оголошення `diagnostics::throw_diagnostic` і генератор випадкових 6-символьних кодів діагностики (`diagnostic_code_gen`).

Наразі ця підсистема **не** викликається жодним іншим компонентом компілятора.

## 2. Документи цього розділу

| Документ | Основні файли |
|---|---|
| [Двигун діагностики](diagnostics-engine.md) | `diagnostic_types.hxx`, `diagnostics_definitions.hxx`, `src/diagnostic_code_generator.cxx` |

**Ціль CMake:** `tkc_diagnostic` *(зверніть увагу на однину відносно каталогу `tkc_diagnostics`)*

---

**Пов’язані матеріали:** [Головний індекс](../index.md) · [Спільна інфраструктура та SourceLocation](../frontend/common-and-source-location.md) · [Система збирання](../development/build-system.md)
