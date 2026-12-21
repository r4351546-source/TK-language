# Типи і модель пам’яті

**Мова:** Українська | [English](../../en/language/types-and-memory-model.md)

---

## 1. Вступ

Ця сторінка описує реалізовані форми типів TK Language, правила для вказівників і посилань, явний синтаксис виділення пам’яті в купі, лексичні області видимості та вимоги до точки входу програми, що забезпечуються `parser` і `semantic::analyzer`.

## 2. Призначення та відповідальність

Сторінка надає мовний огляд, який пов’язує синтаксичні конструкції у `parser` з їхніми семантичними правилами в `analyzer`, не дублюючи повні таблиці внутрішнього API із розділу [Семантичний аналіз](../semantic/index.md).

## 3. Архітектура

### 3.1 Вбудовані типи

| Ключове слово | Токен | `typekind` | Можна оголосити змінну? | Можна виділити через `new`? |
|---|---|---|---|---|
| `int` | `tokenType::INTEGERTYPE` | `typekind::INTEGER` | Так | Так |
| `float` | `tokenType::FLOATTYPE` | `typekind::FLOAT` | Так | Так |
| `char` | `tokenType::CHARTYPE` | `typekind::CHAR` | Так | Так |
| `bool` | `tokenType::BOOLTYPE` | `typekind::BOOL` | Так | Так |
| `void` | `tokenType::VOIDTYPE` | `typekind::VOID` | Лише як `ptr void` (не `void` і не `void&`) | Лише як `ptr void` (`pointerDepth > 0`) |
| *(лише літерал)* | `tokenType::STRING_LITERAL` | `typekind::STRING` | Ключового слова типу немає | Ні |
| `nullptr` *(літерал)* | `tokenType::NULLPTR` | `typekind::NULLPTR` | Сумісний із будь-яким не-посилальним `ptr T` | Ні |

### 3.2 Вказівники та посилання

- **Синтаксис вказівника:** префікс `ptr`, повторений `N` разів (`ptr int`, `ptr ptr int`). `typeinfo::pointerDepth` підраховує токени `ptr`, а `resolvetype()` обгортає `Type::pointerTo(...)` `N` разів.
- **Синтаксис посилання:** опціональний суфікс `&` (`int&`, `ptr int&`). `typeinfo::isref` є булевим прапорцем, тому ланцюжки посилань на посилання (`int&&`) не підтримуються.
- **Розіменування:** як префіксне `*p`, так і постфіксне `p*` створюють `UnaryExpr` із `tokenType::MULTIPLY`. Розіменування `ptr void` семантично заборонено.
- **Взяття адреси:** унарний `&expr` вимагає lvalue (`VariableExpr`, розіменування `UnaryExpr` або згруповане lvalue) і повертає `Type::pointerTo(operand.valueType())`.
- **Сумісність із `nullptr`:** `nullptr` сумісний із будь-яким типом вказівника `ptr T` (`!isRef && pointeeType != nullptr`).

## 4. Внутрішня реалізація

### 4.1 Явне виділення та звільнення пам’яті в купі

У парсері представлені два синтаксиси виділення:

1. **Форма виразу (`newExpr`):** `new T(initializer)`, розбирається в `parser::unary()`.
   - Відхиляє `void` (при `pointerDepth == 0`) та посилання (`isref == true`).
   - Семантичний аналізатор перевіряє `tktype::isCompatible(allocatedType, initializerType)` і повертає `Type::pointerTo(allocatedType)`.
2. **Форма оголошення (`varDeclStmt` з `isHeapAllocated = true`):** обробляється `parser::heapAllocationDeclaration()`, збільшуючи `allocatedType.pointerDepth` на 1.
   - Викликається під охороною `isHeapAllocationDeclaration()`, яка **оголошена та викликана, але не визначена** в репозиторії.

Звільнення виконується через `delete operand` (`delExpr`):
- `delete nullptr` явно дозволено як no-op із типом результату `typekind::VOID`.
- Будь-який інший операнд має бути вказівником без посилання (`isPtr && !isRef && pointeeType != nullptr`); тип результату — `typekind::VOID`.

### 4.2 Константні змінні

- `const T x = expr;` встановлює `varDeclStmt::isconst = true` та `symbol::isconst = true`.
- Константні змінні обов’язково потребують ініціалізатора.
- Пряме переприсвоєння `const`-змінній (навіть у дужках, `(x) = 1`) відхиляється в `analyzeExpression` для `assignmentExpr`.
- Константність **не** є частиною `Type`; вона зберігається лише на рівні `symbol`.

### 4.3 Області видимості та точка входу

- Глобальна область видимості має глибину `0` у `smbTable`.
- Тіла функцій, блоки `{ ... }` та інструкції `for` відкривають вкладені області через `enterscope()` і закривають через `exitscope()`.
- Функція `main` має існувати рівно один раз у глобальній області, повертати `int` (не `ptr int` і не `int&`) і не мати параметрів.

## 5. Публічний API та інтерфейси

Забезпечується методами `parser::parseType`, `parser::unary`, `parser::heapAllocationDeclaration`, `tktype::isCompatible`, `analyzer::resolvetype`, `analyzer::analyzeVariable`, `analyzer::analyzeExpression` та `analyzer::entryPoint`.

## 6. Приклади та сценарії використання

```text
fn int main() {
    const int base = 5;
    int value = base + 1;
    int& alias = value;
    alias = 20;

    ptr int p = new int(alias);
    p* += 10;
    delete p;

    ptr int empty = nullptr;
    delete empty;

    return 0;
}
```

## 7. Обмеження

- **Немає семантики виконання:** без зниження до IR і бекенду `new`/`delete` перевіряються лише статично.
- **Немає неявних числових перетворень:** `int` і `float` **не** сумісні у присвоєннях, `return` чи викликах функцій (`isCompatible` вимагає точного збігу `kind`), хоча змішана бінарна арифметика дає `float`, а оператори `==`/`!=` дозволяють порівнювати числові типи.
- **Немає перевірки `mut`:** `mut` токенізується (`tokenType::mut`), але не парситься й не обробляється семантично.
- **Порушено порядок перевірки посилань:** див. [Інструкції та змінні](../semantic/statements-and-variables.md) про дефект розміщення перевірки часу життя у `analyzeVariable`.
- **Немає перетворення до `ptr void`:** `ptr int` і `ptr void` несумісні за `tktype::isCompatible`.

---

**Пов’язані матеріали:** [Граматика і синтаксис](grammar-and-syntax.md) · [Система типів](../semantic/type-system.md) · [Інструкції та змінні](../semantic/statements-and-variables.md) · [Модель стану пам’яті Safetifier](../safetifier/memory-state.md)
