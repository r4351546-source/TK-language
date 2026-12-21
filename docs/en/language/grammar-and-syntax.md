# Grammar and Syntax

**Language:** English | [Українська](../../uk/language/grammar-and-syntax.md)

---

## 1. Introduction

This page defines the formal EBNF grammar accepted by `SourceLoader` and `parser` based strictly on the current C++20 implementation.

## 2. Purpose and Responsibilities

Contributors extending the lexer, parser, or future lowering pass can use this grammar as a verified baseline without tracing all 793 lines of `parser.cxx` and 95 lines of `memory.cxx`.

## 3. Architecture

Source text passes through two syntactic layers:

1. **Preprocessing / expansion (`SourceLoader`):** consumes `inc` and `use` directives before parsing. Any surviving `inc` or `use` token causes `parser::declaration()` to throw `std::runtime_error("Unexpanded file directive. Use SourceLoader::load() before parsing.")`.
2. **Core grammar (`parser`):** parses declarations, statements, types, and expressions by recursive descent.

## 4. Internal Implementation

### 4.1 Pre-Parse Directives (`SourceLoader`)

```ebnf
inc_directive = "inc" , STRING_LITERAL , ";" ;
use_directive = "use" , "tklib" , "::" , IDENTIFIER , ";" ;
```

### 4.2 Formal EBNF Grammar (`parser`)

```ebnf
program        = { declaration } , EOF ;

declaration    = heap_alloc_decl     (* guarded by unimplemented isHeapAllocationDeclaration() *)
               | fn_decl
               | var_decl
               | statement ;

fn_decl        = "fn" , type , IDENTIFIER , "(" , [ param_list ] , ")" , "{" , { declaration } , "}" ;
param_list     = param , { "," , param } ;
param          = type , IDENTIFIER ;

var_decl       = [ "const" ] , type , IDENTIFIER , [ "=" , expression ] , ";" ;

heap_alloc_decl = <leading token consumed by declaration()> , type , IDENTIFIER , "=" , expression , ";" ;

type           = { "ptr" } , base_type , [ "&" ] ;
base_type      = "int" | "float" | "char" | "bool" | "void" ;

statement      = if_stmt
               | while_stmt
               | for_stmt
               | return_stmt
               | block_stmt
               | expr_stmt ;

if_stmt        = "if" , "(" , expression , ")" , statement , [ "else" , statement ] ;
while_stmt     = "while" , "(" , expression , ")" , statement ;
for_stmt       = "for" , "(" , for_init , [ expression ] , ";" , [ expression ] , ")" , statement ;
for_init       = ";" | var_decl | expr_stmt ;
return_stmt    = "return" , [ expression ] , ";" ;
block_stmt     = "{" , { declaration } , "}" ;
expr_stmt      = expression , ";" ;

expression     = assignment ;
assignment     = logical_or , [ assign_op , assignment ] ;
assign_op      = "=" | "+=" | "-=" | "*=" | "/=" ;
logical_or     = logical_and , { "||" , logical_and } ;
logical_and    = equality , { "&&" , equality } ;
equality       = comparison , { ( "==" | "!=" ) , comparison } ;
comparison     = term , { ( ">" | ">=" | "<" | "<=" ) , term } ;
term           = factor , { ( "+" | "-" ) , factor } ;
factor         = unary , { ( "*" | "/" ) , unary } ;
unary          = "new" , type , "(" , expression , ")"
               | "delete" , unary
               | ( "!" | "-" | "+" | "&" | "*" ) , unary
               | call ;
call           = primary , { "(" , [ arg_list ] , ")" | "*" } ;   (* postfix "*" gated by isPostfixDereference() *)
arg_list       = expression , { "," , expression } ;
primary        = "true" | "false" | "nullptr"
               | INTEGER_LITERAL | FLOAT_LITERAL | STRING_LITERAL | CHAR_LITERAL
               | IDENTIFIER
               | "(" , expression , ")" ;
```

### 4.3 Operator Precedence and Associativity

From lowest to highest precedence:

| Level | Operators | Associativity | Parser method |
|---|---|---|---|
| 1 (lowest) | `=`, `+=`, `-=`, `*=`, `/=` | Right | `assignment()` |
| 2 | `\|\|` | Left | `logicalOr()` |
| 3 | `&&` | Left | `logicalAnd()` |
| 4 | `==`, `!=` | Left | `equality()` |
| 5 | `<`, `<=`, `>`, `>=` | Left | `comparison()` |
| 6 | `+`, `-` | Left | `term()` |
| 7 | `*`, `/` | Left | `factor()` |
| 8 | `new T(e)`, `delete u`, `!`, `-`, `+`, `&`, `*` (prefix) | Right | `unary()` |
| 9 (highest) | `f(args...)`, `*` (postfix dereference) | Left | `call()` |

### 4.4 Postfix Dereference Disambiguation (`p*`)

`p*` is parsed as postfix dereference (`UnaryExpr` with `tokenType::MULTIPLY`) **only** when the token immediately following `*` is one of:

`;`, `)`, `}`, `,`, `eof`, `=`, `+=`, `-=`, `*=`, `/=`, `+`, `-`, `/`, `==`, `!=`, `<`, `>`, `<=`, `>=`, `&&`, `||`.

Notably, `tokenType::MULTIPLY` is **not** in that switch list, so `a * *b` or `p**q` is not treated as postfix dereference before another `*`.

## 5. Public API and Interfaces

Grammar enforcement is implemented by `SourceLoader` (`source_loader.hxx`), `lexer` (`lexer.hxx`), and `parser` (`parser.hxx`).

## 6. Examples and Usage Scenarios

Valid syntax according to the implemented grammar:

```text
inc "math.tk";
use tklib::ios;

fn int add(int a, int b) {
    return a + b;
}

fn int main() {
    int x = 10;
    ptr int p = &x;
    p* = add(x, 5);
    ptr int h = new int(42);
    delete h;
    return 0;
}
```

## 7. Limitations

- **Tokenized but unparsed keyword:** `mut` is recognized by `readIdentifier()` (`tokenType::mut`), but neither `parser` nor `semantic` handles it.
- **Missing predicate definition:** `parser::isHeapAllocationDeclaration()` is declared and called in `declaration()` (`parser.cxx`), but has no definition anywhere in the repository; the `new int p = 42;` declaration form therefore cannot currently link.
- **No `string` type keyword:** String literals exist (`STRING_LITERAL`, `typekind::STRING`), but there is no `string` keyword in `lexer` or `parseType()`.
- **No `break`/`continue`, arrays, structs, `stat`, `++`/`--`, `%`, or bitwise operators** in `lexer` or `parser`.
- **Single-line comments only:** Only `// ...` is skipped; `/* ... */` is tokenized as operators.

---

**Related:** [Types and Memory Model](types-and-memory-model.md) · [Lexer](../frontend/lexer.md) · [Parser](../frontend/parser.md) · [SourceLoader](../frontend/source-loader.md)
