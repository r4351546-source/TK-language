# Семантичний аналізатор

**Мова:** Українська | [English](../../en/semantic/analyzer.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_static_analysis/semantic/analyzer/analyzer.{hxx,cxx}`  
**Розділені файли реалізації:** `expressions.cxx`, `statements.cxx`, `variables.cxx`  
**Ціль CMake:** `tkc_semantic`

`class analyzer` керує семантичною валідацією AST, підтримуючи таблицю символів, поточний тип повернення функції, лічильник помилок і перевірку точки входу.

## 2. Призначення та відповідальність

- Скидати стан аналізатора на початку кожного виклику `mainanalyzer(const program&)`.
- Перевіряти всі інструкції верхнього рівня в порядку оголошення (один прохід).
- Валідувати оголошення функцій, унікальність/типи параметрів і гарантоване повернення значення у не-`void` функціях.
- Перетворювати синтаксичний `typeinfo` на семантичний `Type` через `resolvetype()`.
- Забезпечувати контракт точки входу `fn int main()`.
- Надавати допоміжні предикати `isLValue`, `isBool`, `isVoid`, `isNumeric` та `reportError`.

## 3. Архітектура

Внутрішній стан `class analyzer`:

| Поле | Тип | Призначення |
|---|---|---|
| `symbols` | `smbTable` | Оголошення в областях видимості |
| `currentReturnType` | `Type` | Тип повернення активної функції (`INVALID` у глобальній області) |
| `insideFunction` | `bool` | Зберігається/відновлюється в `analyzeFunction` (наразі не читається) |
| `loopDepth` | `size_t` | Скидається в `mainanalyzer` (наразі не змінюється й не читається) |
| `errorCount` | `size_t` | Збільшується у `reportError` |

```mermaid
flowchart TD
    MA["mainanalyzer(ast)"] --> RESET["скинути symbols, currentReturnType, insideFunction, loopDepth, errorCount"]
    RESET --> LOOP["для кожної інструкції верхнього рівня"]
    LOOP --> STMT["analyzeStatement(*stmt)"]
    STMT --> FN["analyzeFunction"]
    STMT --> VAR["analyzeVariable"]
    STMT --> EX["analyzeExpression"]
    LOOP --> EP["entryPoint(ast)"]
    EP --> RET["return valid && errorCount == 0"]
```

## 4. Внутрішня реалізація

### 4.1 `mainanalyzer(const program& ast)`

1. Скидає `symbols = smbTable{}`, `currentReturnType = Type{INVALID}`, `insideFunction = false`, `loopDepth = 0`, `errorCount = 0`.
2. Обходить `ast.statements`, повідомляючи `"Null statement in program"` на нульові вказівники, і викликає `analyzeStatement(*statement)`.
3. Викликає `entryPoint(ast)`.
4. Повертає `valid && errorCount == 0`.

### 4.2 `analyzeFunction(const fnstmt& function)`

1. Розв’язує `returnType = resolvetype(function.returnType)`; відхиляє `INVALID`.
2. Відхиляє дублікат імені в **поточній** області (`symbols.lookupcurrent(name)`).
3. Розв’язує типи всіх параметрів; відхиляє `INVALID` та чистий `VOID` (`isVoid`). Якщо хоча б один параметр некоректний, повертає `false` без оголошення функції.
4. Оголошує символ функції у зовнішній області **до** аналізу її тіла (дозволяє пряму рекурсію).
5. Зберігає/оновлює `currentReturnType` і `insideFunction`, викликає `symbols.enterscope()`.
6. Оголошує кожен параметр (`symbolKind::PARAMETER`), відхиляючи дублікати імен.
7. Аналізує кожну інструкцію тіла.
8. Якщо `!isVoid(returnType)`, перевіряє, чи принаймні одна інструкція верхнього рівня тіла задовольняє `statementAlwaysReturns(*statement)`.
9. Викликає `symbols.exitscope()` і відновлює `currentReturnType` та `insideFunction`.

### 4.3 `statementAlwaysReturns(const stmt&)`

Консервативна перевірка гарантованого повернення:
- `returnstmt` → `true`
- `Blockstmt` → `true`, якщо **будь-яка** дочірня інструкція завжди повертає
- `Ifstmt` → `true`, лише якщо є обидві гілки `thenBranch` і `elseBranch` та обидві завжди повертають
- Усе інше (`whileStmt`, `forStmt` тощо) → `false`

### 4.4 `resolvetype(const typeinfo&)`

1. Відображає `baseType.TokenType`: `INTEGERTYPE`, `FLOATTYPE`, `CHARTYPE`, `BOOLTYPE`, `VOIDTYPE`; інше → `INVALID`.
2. Обгортає `Type::pointerTo(result)` рівно `type.pointerDepth` разів.
3. Якщо `type.isref`, обгортає `Type::referenceTo(result)` і перевіряє `result.isValidReference()` (відхиляє `void&`).

### 4.5 `entryPoint(const program& ast)`

- Шукає серед інструкцій **верхнього рівня** `fnstmt` з іменем `"main"`.
- Відхиляє кілька `main` (`"Multiple entry points found"`).
- Відхиляє відсутній `main` (`"Entry point 'main' not found"`).
- Вимагає `returnType.kind == typekind::INTEGER && !returnType.isPtr && !returnType.isRef`.
- Вимагає `mainFunction->parameters.empty()`.

### 4.6 Допоміжні предикати

- `isLValue(const Expr&)`: `true` для `VariableExpr`, `UnaryExpr` із `tokenType::MULTIPLY` або `groupingExpr` навколо lvalue.
- `isBool(Type)`: розгортає `valueType()`, перевіряє `!isPtr && !isRef && kind == BOOL`.
- `isVoid(Type)`: перевіряє `kind == VOID && !isPtr && !isRef` (не розгортає посилання; `void&` уже заборонено).
- `isNumeric(Type)`: розгортає `valueType()`, перевіряє `!isPtr && !isRef && (INTEGER || FLOAT)`.
- `reportError(const std::string&)`: друкує `"Semantic error: " + message` у `std::cerr` та інкрементує `errorCount`.

## 5. Публічний API та інтерфейси

| Символ | Видимість | Сигнатура |
|---|---|---|
| `analyzer::mainanalyzer` | Public | `bool mainanalyzer(const program& ast)` |

Усі інші методи є `private`.

## 6. Приклади та сценарії використання

```cpp
analyzer sem;
if (!sem.mainanalyzer(ast)) {
    // Помилки виведено у std::cerr
}
```

Через один прохід зверху вниз функція `foo`, яка викликає `bar`, оголошену **нижче** у файлі, отримає помилку `"undefined function: bar"`.

## 7. Обмеження

- **Однопрохідний порядок:** немає попередніх оголошень або препроходу для функцій верхнього рівня; взаємна рекурсія не підтримується.
- **Немає інтеграції з діагностикою:** пише напряму в `std::cerr` без файлу/рядка/колонки та `tkc_diagnostics`.
- **Невикористовувані поля:** `insideFunction` і `loopDepth` ніде не читаються (`break`/`continue` відсутні).
- **Вкладені функції:** `analyzeStatement` дозволяє `fnstmt` усередині блоків та інших функцій.
- **Помилка регістру `#include`:** `analyzer.hxx` використовує `#include "Type/type.hxx"` (велика `T` замість `type/`).

---

**Пов’язані матеріали:** [Індекс семантики](index.md) · [Аналіз виразів](expressions.md) · [Інструкції та змінні](statements-and-variables.md) · [Символи та області видимості](symbols-and-scopes.md)
