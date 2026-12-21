# Frontend (`compiler/tkc_frontend/`)

**Language:** English | [Українська](../../uk/frontend/index.md)

---

## 1. Purpose

The frontend converts `.tk` and `.tkl` source files into an Abstract Syntax Tree (`program`). It is decomposed into four modules across three static CMake libraries (`tkc_file_source`, `tkc_include_sourcre_get`, `tkc_lexer`, `tkc_parser`) plus header-only AST definitions.

## 2. Documents in This Section

| Document | Primary source files | CMake target |
|---|---|---|
| [Common Infrastructure and Source Location](common-and-source-location.md) | `common/file/file.{hxx,cxx}`, `common/sourcepos.hxx` | `tkc_file_source` |
| [SourceLoader](source-loader.md) | `common/source/source_loader.{hxx,cxx}` | `tkc_include_sourcre_get` |
| [Lexer](lexer.md) | `lexer/tokens.hxx`, `lexer/lexer.hxx`, `lexer/src/{lexer,read_identifiers,read_operators}.cxx` | `tkc_lexer` |
| [AST](ast.md) | `ast/{ast,exprs,stmts}.hxx` | Header-only (`tkc_includes`) |
| [Parser](parser.md) | `parser/parser.hxx`, `parser/src/{parser,memory}.cxx` | `tkc_parser` |

## 3. Pipeline Overview

```mermaid
flowchart LR
    DISK[".tk / .tkl files"] --> FILE["file::readFile()"]
    FILE --> LEX1["lexer::mainlexer()"]
    LEX1 --> SL["SourceLoader::expandFile()"]
    SL --> TOK["std::vector&lt;token&gt; (1 trailing eof)"]
    TOK --> PAR["parser::mainparse()"]
    PAR --> AST["program (AST)"]
```

---

**Related:** [Documentation Index](../index.md) · [Language Reference](../language/index.md) · [Semantic Analysis](../semantic/index.md) · [Build System](../development/build-system.md)
