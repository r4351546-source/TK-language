# Інструкції та змінні

**Мова:** Українська | [English](../../en/semantic/statements-and-variables.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_static_analysis/semantic/analyzer/{statements.cxx, variables.cxx}`  
**Методи:** `analyzer::analyzeStatement(const stmt&)` та `analyzer::analyzeVariable(const varDeclStmt&)`

Ці файли реалізують перевірку інструкцій потоку керування, переходи лексичних областей видимості, перевірку `return` (включно з поверненням локальних посилань) і оголошення змінних та змінних у купі.

## 2. Призначення та відповідальність

- Диспетчеризувати всі 8 підкласів `stmt`.
- Вимагати тип `bool` для умов `if`, `while` та `for`.
- Керувати вкладеними областями для `Blockstmt` і `forStmt`.
- Відхиляти `return` поза функцією, зайві/відсутні значення, несумісні типи повернення та повернення посилань на локальні змінні (`referentDepth > 0`).
- Валідувати оголошення змінних, обов’язковість ініціалізатора для `const`/посилань, оголошення в купі та перенесення `referentScopeDepth`.

## 3. Архітектура

`analyzeStatement` викликає `analyzeVariable` для `varDeclStmt`, `analyzeFunction` для `fnstmt` і `analyzeExpression` для виразів та умов.

## 4. Внутрішня реалізація

### 4.1 Диспетчеризація інструкцій (`statements.cxx`)

| Вузол AST | Нова область? | Виконувана перевірка |
|---|---|---|
| `varDeclStmt` | Ні | Делегує до `analyzeVariable` |
| `fnstmt` | Усередині `analyzeFunction` | Делегує до `analyzeFunction` |
| `Blockstmt` | Так | Обходить дочірні вузли, звітує про `nullptr`, закриває область |
| `Ifstmt` | Ні (вкладений блок створює свою) | Умова має задовольняти `isBool`; аналізує `thenBranch` і `elseBranch` |
| `whileStmt` | Ні | Умова має задовольняти `isBool`; аналізує `body` |
| `forStmt` | Так | Аналізує `initializer`, `condition` (`isBool`), `increment` (не `INVALID`), `body`; закриває область |
| `expressionstmt` | Ні | Не-null `expression`; валідна при типі != `INVALID` |
| `returnstmt` | Ні | Див. §4.2 |

### 4.2 Перевірка `returnstmt`

1. Відхиляє, якщо `currentReturnType.kind == typekind::INVALID` (`"return statement outside function"`).
2. Якщо `!returnNode->value`: вимагає `currentReturnType.kind == typekind::VOID`.
3. Якщо `returnNode->value`:
   - Аналізує `valueType`; відхиляє `INVALID`.
   - Відхиляє, якщо `currentReturnType.kind == typekind::VOID`.
   - Якщо `currentReturnType.isRef`:
     - Вимагає `isLValue(*returnNode->value)`.
     - Знімає обгортки `groupingExpr`; для `VariableExpr` шукає символ і обчислює `referentDepth = found->type.isRef ? found->referentScopeDepth : found->scopeDepth`. Відхиляє, якщо `referentDepth > 0` (`"Cannot return reference to local variable"`).
   - Перевіряє `tktype::isCompatible(currentReturnType, valueType)`.

**Крайній випадок:** для `return x;` у функції, що повертає `int&`, перевіряється `tktype::isCompatible(int&, int)` — оскільки `valueType` **не** обгортається у посилання, повернення глобального `int` через `int&` відхиляється (проходить лише повернення вже існуючого глобального `int&`).

### 4.3 `analyzeVariable(const varDeclStmt&)` (`variables.cxx`)

1. Відхиляє порожнє ім’я.
2. Розв’язує `variableType = resolvetype(variable.type)`; відхиляє `INVALID` і чистий `VOID` (дозволяє `ptr void`).
3. Відхиляє повторне оголошення в поточній області через `symbols.lookupcurrent(name)`.
4. Вимагає ініціалізатор для `variable.isconst` або `variableType.isRef`.
5. **Гілка виділення в купі (`variable.isHeapAllocated`):**
   - Вимагає `variableType.isPtr && variableType.pointeeType` і не-null ініціалізатор.
   - Відхиляє чистий `VOID` pointee (`allocatedType.kind == VOID && !allocatedType.isPtr`).
   - Перевіряє `tktype::isCompatible(allocatedType, initializerType)`.
6. **Звичайна гілка ініціалізатора (`else if (variable.initializer)`):**
   - **Перевірений дефект потоку керування:** усередині `if (variableType.isRef)` блок перевірки часу життя (`targetLifetime > symbols.currentScopeDepth()`) помилково розміщено **всередині** `if (!isLValue(*variable.initializer))` перед `return false;`. Тому валідні lvalue-посилання пропускають цю перевірку, а невалідні rvalue виконують її перед поверненням `false`.
   - Аналізує `initializerType` і перевіряє `tktype::isCompatible(variableType.valueType(), initializerType.valueType())`.
7. Створює `symbol`; для `variableType.isRef` знімає `groupingExpr` і переносить `referentScopeDepth` із символу цілі (зберігаючи глибину первинного об’єкта в ланцюжках `int& b = a;`).
8. Вставляє через `symbols.declare(variableSymbol)`.

## 5. Публічний API та інтерфейси

Обидва методи є `private`-членами `class analyzer` в `analyzer.hxx`.

## 6. Приклади та сценарії використання

```text
int g = 1;
fn int& bad() {
    int local = 2;
    return local; // Помилка: "Cannot return reference to local variable"
}
fn int main() {
    int a = 5;
    int& b = a;   // b.referentScopeDepth = a.scopeDepth (1)
    int& c = b;   // c.referentScopeDepth = b.referentScopeDepth (1)
    return 0;
}
```

## 7. Обмеження

- **Помилкове розміщення перевірки часу життя в `analyzeVariable`:** `targetLifetime > symbols.currentScopeDepth()` виконується лише всередині `if (!isLValue(*variable.initializer))`.
- **Немає перевірки `const` при ініціалізації посилань:** `const int c = 1; int& r = c;` допускається.
- **Невідповідність `return` для посилань:** `isCompatible(currentReturnType, valueType)` відхиляє повернення глобального не-посилання з `fn int& f()`.
- **Немає перевірки читання неініціалізованих змінних.**
- **Немає аналізу визначеного присвоєння або мертвого коду.**
- **Дефект повернення `ptr void`:** `statements.cxx` перевіряє `currentReturnType.kind == typekind::VOID` замість `isVoid(currentReturnType)`, тому функція з типом повернення `ptr void` помилково отримує `"void function cannot return a value"`.

---

**Пов’язані матеріали:** [Семантичний аналізатор](analyzer.md) · [Аналіз виразів](expressions.md) · [Символи та області видимості](symbols-and-scopes.md) · [Перевірені проблеми](../development/verified-issues.md)
