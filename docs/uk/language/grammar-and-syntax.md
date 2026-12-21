# Граматика і синтаксис

**Мова:** Українська | [English](../../en/language/grammar-and-syntax.md)

---

## 1. Вступ

Ця сторінка визначає формальну граматику EBNF, яку приймають `SourceLoader` та `parser`, виключно на основі поточної реалізації C++20.

## 2. Призначення та відповідальність

Контриб’ютори, які розширюють лексер, парсер або майбутній прохід зниження до IR, можуть використовувати цю граматику як перевірену основу без необхідності вручну розбирати всі 793 рядки `parser.cxx` і 95 рядків `memory.cxx`.

## 3. Архітектура

Сирцевий текст проходить два синтаксичні рівні:

1. **Попередня обробка / розгортання (`SourceLoader`):** споживає директиви `inc` та `use` до парсингу. Будь-який нерозгорнутий токен `inc` або `use` змушує `parser::declaration()` кинути `std::runtime_error("Unexpanded file directive. Use SourceLoader::load() before parsing.")`.
2. **Базова граматика (`parser`):** розбирає оголошення, інструкції, типи та вирази методом рекурсивного спуску.

## 4. Внутрішня реалізація

### 4.1 Директиви до парсингу (`SourceLoader`)

```ebnf
inc_directive = "inc" , STRING_LITERAL , ";" ;
use_directive = "use" , "tklib" , "::" , IDENTIFIER , ";" ;
```

### 4.2 Формальна граматика EBNF (`parser`)

```ebnf
program        = { declaration } , EOF ;

declaration    = heap_alloc_decl     (* перевіряється невизначеною isHeapAllocationDeclaration() *)
               | fn_decl
               | var_decl
               | statement ;

fn_decl        = "fn" , type , IDENTIFIER , "(" , [ param_list ] , ")" , "{" , { declaration } , "}" ;
param_list     = param , { "," , param } ;
param          = type , IDENTIFIER ;

var_decl       = [ "const" ] , type , IDENTIFIER , [ "=" , expression ] , ";" ;

heap_alloc_decl = <початковий токен спожито у declaration()> , type , IDENTIFIER , "=" , expression , ";" ;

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
call           = primary , { "(" , [ arg_list ] , ")" | "*" } ;   (* постфіксний "*" обмежений isPostfixDereference() *)
arg_list       = expression , { "," , expression } ;
primary        = "true" | "false" | "nullptr"
               | INTEGER_LITERAL | FLOAT_LITERAL | STRING_LITERAL | CHAR_LITERAL
               | IDENTIFIER
               | "(" , expression , ")" ;
```

### 4.3 Пріоритети та асоціативність операторів

Від найнижчого до найвищого пріоритету:

| Рівень | Оператори | Асоціативність | Метод парсера |
|---|---|---|---|
| 1 (найнижчий) | `=`, `+=`, `-=`, `*=`, `/=` | Права | `assignment()` |
| 2 | `\|\|` | Ліва | `logicalOr()` |
| 3 | `&&` | Ліва | `logicalAnd()` |
| 4 | `==`, `!=` | Ліва | `equality()` |
| 5 | `<`, `<=`, `>`, `>=` | Ліва | `comparison()` |
| 6 | `+`, `-` | Ліва | `term()` |
| 7 | `*`, `/` | Ліва | `factor()` |
| 8 | `new T(e)`, `delete u`, `!`, `-`, `+`, `&`, `*` (префіксний) | Права | `unary()` |
| 9 (найвищий) | `f(args...)`, `*` (постфіксне розіменування) | Ліва | `call()` |

### 4.4 Розрізнення постфіксного розіменування (`p*`)

`p*` розбирається як постфіксне розіменування (`UnaryExpr` із `tokenType::MULTIPLY`) **лише** тоді, коли наступним токеном після `*` є один із:

`;`, `)`, `}`, `,`, `eof`, `=`, `+=`, `-=`, `*=`, `/=`, `+`, `-`, `/`, `==`, `!=`, `<`, `>`, `<=`, `>=`, `&&`, `||`.

Зокрема, `tokenType::MULTIPLY` **не** входить до цього переліку, тому `a * *b` або `p**q` не розглядається як постфіксне розіменування перед іншим `*`.

## 5. Публічний API та інтерфейси

Дотримання граматики реалізоване в `SourceLoader` (`source_loader.hxx`), `lexer` (`lexer.hxx`) і `parser` (`parser.hxx`).

## 6. Приклади та сценарії використання

Коректний синтаксис згідно з реалізованою граматикою:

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

## 7. Обмеження

- **Ключове слово токенізується, але не парситься:** `mut` розпізнається у `readIdentifier()` (`tokenType::mut`), однак ні `parser`, ні `semantic` його не обробляють.
- **Відсутнє визначення предиката:** `parser::isHeapAllocationDeclaration()` оголошено та викликається в `declaration()` (`parser.cxx`), але визначення відсутнє в репозиторії; тому форма оголошення `new int p = 42;` наразі не лінкується.
- **Немає ключового слова типу `string`:** рядкові літерали існують (`STRING_LITERAL`, `typekind::STRING`), але ключове слово `string` відсутнє у `lexer` і `parseType()`.
- **Немає `break`/`continue`, масивів, структур, `stat`, `++`/`--`, `%` і побітових операторів** у `lexer` та `parser`.
- **Лише однорядкові коментарі:** пропускаються тільки `// ...`; `/* ... */` токенізується як оператори.

---

**Пов’язані матеріали:** [Типи і модель пам’яті](types-and-memory-model.md) · [Лексер](../frontend/lexer.md) · [Парсер](../frontend/parser.md) · [SourceLoader](../frontend/source-loader.md)
