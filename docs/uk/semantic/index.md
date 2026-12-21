# Семантичний аналіз (`compiler/tkc_static_analysis/semantic/`)

**Мова:** Українська | [English](../../en/semantic/index.md)

---

## 1. Призначення

Фронтенд-семантичний аналіз перевіряє AST-програми (`program`), створені `parser`: оголошення, типи, області видимості, lvalue, час життя посилань (через глибину області видимості), незмінність `const`, сигнатури функцій, шляхи повернення та точку входу `main`.

Він відокремлений від **SAIR**, який працює з IR (`IRFunction`) усередині `safetifier/sair/`.

## 2. Документи цього розділу

| Документ | Основні файли |
|---|---|
| [Система типів](type-system.md) | `type/type.hxx`, `type/type.cxx` |
| [Символи та області видимості](symbols-and-scopes.md) | `symbol/symbol.hxx`, `symbol/symbol.cxx`, `symboltable/smbtable.hxx`, `symboltable/smb.cxx` |
| [Семантичний аналізатор](analyzer.md) | `analyzer/analyzer.hxx`, `analyzer/analyzer.cxx` |
| [Аналіз виразів](expressions.md) | `analyzer/expressions.cxx` |
| [Інструкції та змінні](statements-and-variables.md) | `analyzer/statements.cxx`, `analyzer/variables.cxx` |

**Ціль CMake:** `tkc_semantic`  
**Збірний заголовок:** `include/semantic.hxx`

---

**Пов’язані матеріали:** [Головний індекс](../index.md) · [Фронтенд](../frontend/index.md) · [Довідник мови](../language/index.md) · [Індекс SAIR](../safetifier/sair/index.md)
