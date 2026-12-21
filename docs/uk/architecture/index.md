# Архітектура

**Мова:** Українська | [English](../../en/architecture/index.md)

---

## 1. Призначення

Цей розділ документує архітектурну організацію `tkc` у тому вигляді, в якому вона реалізована в репозиторії, відокремлюючи перевірені зв’язки між компонентами від цільового наскрізного конвеєра компілятора, описаного в `ARCHITECTURE.md`.

## 2. Документи цього розділу

| Документ | Зміст |
|---|---|
| [Архітектурний огляд](overview.md) | Цільові та фактично реалізовані рівні, межі компонентів, граф залежностей, ключові архітектурні інваріанти |
| [Потік даних і конвеєр](data-flow-and-pipeline.md) | Точні типи даних між етапами, збірні заголовкові файли в `include/`, відсутня інтеграційна логіка |
| [Еволюція репозиторію](repository-evolution.md) | Структурна еволюція за історією Git (гілка `maintk`) та поточна організація каталогів |

## 3. Коротке зведення залежностей

- `tkc_frontend/common/source` залежить від `tkc_frontend/lexer` та `tkc_frontend/common/file`.
- `tkc_frontend/parser` приймає `std::vector<token>` від `lexer`/`SourceLoader` і повертає `program` (`ast/`).
- `tkc_static_analysis/semantic` приймає `program` (`ast/`).
- `tkc_ir_middleend` є автономним (не залежить від типів AST або семантичного аналізу).
- `tkc_static_analysis/safetifier/sair` використовує `IRFunction` та `IRInstruction` із `tkc_ir_middleend`, а також `MemoryState` / `MemoryStateMerger` із `safetifier/state`.
- `tkc_diagnostics` залежить від `SourceLocation` (`compiler/tkc_frontend/common/sourcepos.hxx`).

---

**Пов’язані матеріали:** [Головний індекс](../index.md) · [Фронтенд](../frontend/index.md) · [Семантичний аналіз](../semantic/index.md) · [Проміжне представлення](../intermediate-representation/index.md) · [Safetifier і SAIR](../safetifier/index.md) · [Система збирання](../development/build-system.md)
