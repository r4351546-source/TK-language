# Фронтенд (`compiler/tkc_frontend/`)

**Мова:** Українська | [English](../../en/frontend/index.md)

---

## 1. Призначення

Фронтенд перетворює сирцеві файли `.tk` і `.tkl` на абстрактне синтаксичне дерево (`program`). Він складається з чотирьох модулів у складі статичних бібліотек CMake (`tkc_file_source`, `tkc_include_sourcre_get`, `tkc_lexer`, `tkc_parser`) та заголовкових файлів AST.

## 2. Документи цього розділу

| Документ | Основні файли | Ціль CMake |
|---|---|---|
| [Спільна інфраструктура та SourceLocation](common-and-source-location.md) | `common/file/file.{hxx,cxx}`, `common/sourcepos.hxx` | `tkc_file_source` |
| [SourceLoader](source-loader.md) | `common/source/source_loader.{hxx,cxx}` | `tkc_include_sourcre_get` |
| [Лексер](lexer.md) | `lexer/tokens.hxx`, `lexer/lexer.hxx`, `lexer/src/{lexer,read_identifiers,read_operators}.cxx` | `tkc_lexer` |
| [AST](ast.md) | `ast/{ast,exprs,stmts}.hxx` | Лише заголовки (`tkc_includes`) |
| [Парсер](parser.md) | `parser/parser.hxx`, `parser/src/{parser,memory}.cxx` | `tkc_parser` |

## 3. Огляд конвеєра

```mermaid
flowchart LR
    DISK["файли .tk / .tkl"] --> FILE["file::readFile()"]
    FILE --> LEX1["lexer::mainlexer()"]
    LEX1 --> SL["SourceLoader::expandFile()"]
    SL --> TOK["std::vector&lt;token&gt; (1 кінцевий eof)"]
    TOK --> PAR["parser::mainparse()"]
    PAR --> AST["program (AST)"]
```

---

**Пов’язані матеріали:** [Головний індекс](../index.md) · [Довідник мови](../language/index.md) · [Семантичний аналіз](../semantic/index.md) · [Система збирання](../development/build-system.md)
