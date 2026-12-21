# Аналіз виразів

**Мова:** Українська | [English](../../en/semantic/expressions.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_static_analysis/semantic/analyzer/expressions.cxx`  
**Метод:** `Type analyzer::analyzeExpression(const Expr& expression)`

Метод здійснює диспетчеризацію по всіх 9 підкласах `Expr` через `dynamic_cast`, повертаючи `Type{typekind::INVALID}` після виклику `reportError()`.

## 2. Призначення та відповідальність

Перевіряє типи літералів, пошук ідентифікаторів, дужки, `new`/`delete`, унарні оператори (`-`, `+`, `!`, `&`, `*`), бінарні оператори, присвоєння (включно з перевіркою `const`) і виклики функцій (кількість аргументів, типи та вимогу lvalue для параметрів-посилань).

## 3. Архітектура

Усі гілки повертають розв’язаний `Type`. Помилки коротко замикаються на `invalid` (`Type{typekind::INVALID}`), пригнічуючи каскадні повідомлення.

## 4. Внутрішня реалізація

### 4.1 Матриця правил для виразів

| Вузол AST | Допустимі операнди / передумови | Тип результату |
|---|---|---|
| `LiteralExpr` | `STRING_LITERAL`, `INTEGER_LITERAL`, `FLOAT_LITERAL`, `CHAR_LITERAL`, `NULLPTR`, `TRUE`, `FALSE` | `STRING`, `INTEGER`, `FLOAT`, `CHAR`, `NULLPTR`, `BOOL` |
| `VariableExpr` | Має існувати у `symbols.lookup(name)` і не мати `kind == FUNCTION` | `found->type` (може бути посиланням `T&`) |
| `groupingExpr` | `expression != nullptr` | `analyzeExpression(*expression)` |
| `newExpr` | Не-null `initializer`; `allocatedType` не `INVALID`, не `VOID`, не `isRef`; `isCompatible(allocatedType, initializerType)` | `Type::pointerTo(allocatedType)` |
| `delExpr` | Не-null `operand`; або `NULLPTR` (не вказівник), або `isPtr && !isRef && pointeeType != nullptr` | `Type{VOID}` |
| `UnaryExpr` (`+`, `-`) | `isNumeric(operand)` | `operand.valueType()` |
| `UnaryExpr` (`!`) | `isBool(operand)` | `Type{BOOL}` |
| `UnaryExpr` (`&`) | `isLValue(*unary->right)` | `Type::pointerTo(operand.valueType())` |
| `UnaryExpr` (`*`) | `pointerType = operand.valueType()`; має бути `isPtr && pointeeType != nullptr`; pointee не чистий `VOID` | `pointee.valueType()` |
| `BinaryExpr` (`+`, `-`, `*`, `/`) | Обидва `isNumeric` | `FLOAT`, якщо `left.kind == FLOAT \|\| right.kind == FLOAT`, інакше `INTEGER` |
| `BinaryExpr` (`==`, `!=`) | `isCompatible(left, right)` АБО обидва `isNumeric` | `Type{BOOL}` |
| `BinaryExpr` (`<`, `>`, `<=`, `>=`) | Обидва `isNumeric` | `Type{BOOL}` |
| `BinaryExpr` (`&&`, `\|\|`) | Обидва `isBool` | `Type{BOOL}` |
| `assignmentExpr` (`=`) | Знімає `groupingExpr` з цілі для перевірки `const` і не-`FUNCTION`; `isCompatible(targetType, valueType)` (обидва через `valueType()`) | `targetType` |
| `assignmentExpr` (`+=`, `-=`, `*=`, `/=`) | Обидва `isNumeric`; `resultType = (є FLOAT) ? FLOAT : INTEGER`; перевіряє `isCompatible(targetType, resultType)` | `targetType` |
| `callExpr` | `callee` — `VariableExpr`, що позначає `FUNCTION`; збіг кількості аргументів; перевірка кожного аргументу (див. §4.2) | `function->type` |

### 4.2 Важливі деталі та крайні випадки

1. **`newExpr` відхиляє `ptr void`:** на відміну від `parser::unary()` (який дозволяє `new ptr void(...)`, бо `pointerDepth > 0`), `expressions.cxx` перевіряє `allocatedType.kind == typekind::VOID` *без* перевірки `!allocatedType.isPtr`! Оскільки `Type::pointerTo(VOID)` зберігає `kind == VOID`, `new ptr void(...)` семантично відхиляється.
2. **Змішана арифметика з посиланнями:** для `+`/`-`/`*`/`/` перевіряється `left.kind == typekind::FLOAT || right.kind == typekind::FLOAT` — це працює й для посилань, бо `Type::referenceTo(FLOAT)` зберігає `kind == FLOAT`.
3. **Параметри-посилання у `callExpr`:**
   - Коли `parameterType.isRef == true`, аргумент має задовольняти `isLValue` І `tktype::isCompatible(parameterType.valueType(), argumentType.valueType())`.
   - Коли `parameterType.isRef == false`, викликається `tktype::isCompatible(parameterType, argumentType)` **без** розгортання `argumentType.valueType()`. Тому передача змінної типу `int&` у параметр типу `int` завершується помилкою типізації!
4. **Перевірка `const` у `assignmentExpr`:** блокується лише пряме присвоєння `const`-змінній (можливо в дужках `(c) = 1`). Зміна через вказівник (`ptr int p = &c; *p = 1;`) **не** блокується, бо `const` не входить до `Type`.
5. **`assignmentExpr` не повторює перевірку `isLValue(target)`:** він покладається на `parser::isAssignmentTarget()`.
6. **Складене присвоєння `int += float`:** відхиляється, бо `resultType` дорівнює `FLOAT`, що несумісно з `INTEGER`.

## 5. Публічний API та інтерфейси

`Type analyzer::analyzeExpression(const Expr& expression)` — приватний допоміжний метод, який викликається з `analyzeStatement` і `analyzeVariable`.

## 6. Приклади та сценарії використання

```text
fn int f(int& r) { return r; }
fn int main() {
    int x = 1;
    int& a = x;
    int y = f(x);   // коректно: x є lvalue типу int
    // f(1);        // помилка: літерал не є lvalue
    // delete 5;    // помилка: delete вимагає операнд-вказівник
    return y;
}
```

## 7. Обмеження

- **Немає непрямих викликів функцій:** `callExpr::callee` має бути `VariableExpr` з іменем оголошеної `FUNCTION`.
- **Дефект передачі посилання за значенням:** передача змінної `int&` у параметр `int` відхиляється через відсутність `valueType()` у не-посилальній гілці `callExpr`.
- **`new ptr void(...)` відхиляється** через відсутність перевірки `!allocatedType.isPtr`.
- **Немає арифметики вказівників** (`p + 1` відхиляється).
- **Немає перевірок double-free / UAF** у семантичному аналізі (призначення Safetifier/SAIR).

---

**Пов’язані матеріали:** [Семантичний аналізатор](analyzer.md) · [Система типів](type-system.md) · [Інструкції та змінні](statements-and-variables.md)
