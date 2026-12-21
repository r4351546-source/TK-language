# Семантична система типів

**Мова:** Українська | [English](../../en/semantic/type-system.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_static_analysis/semantic/type/type.{hxx,cxx}`  
**Ціль CMake:** `tkc_semantic`

Семантична система типів надає рекурсивне представлення `Type`, конструктори вказівників і посилань, форматування у рядок та структурну перевірку сумісності типів. Вона незалежна від `typeinfo` в AST і `IRType` в IR.

## 2. Призначення та відповідальність

- Представляти примітивні типи, вказівники, посилання, `string`, `nullptr` та `invalid`.
- Рекурсивно будувати ланцюжки вказівників (`ptr ptr T`) та однорівневі посилання (`T&`).
- Розгортати посилання через `valueType()` і валідувати ціль посилання через `isValidReference()`.
- Визначати строгу сумісність між очікуваним і фактичним типами через `tktype::isCompatible`.

## 3. Архітектура

```cpp
enum class typekind {
    INTEGER, FLOAT, CHAR, BOOL, VOID, STRING, NULLPTR, INVALID
};

struct Type {
    typekind kind = typekind::INVALID;
    bool isPtr = false;
    bool isRef = false;
    std::shared_ptr<Type> pointeeType;
    ...
};
```

Оскільки `pointeeType` — це `std::shared_ptr<Type>`, копіювання `Type` дешеве й безпечне, а глибоко вкладені вказівники спільно володіють незмінними внутрішніми вузлами.

## 4. Внутрішня реалізація

### 4.1 Фабричні та допоміжні методи `Type`

| Метод | Поведінка |
|---|---|
| `Type::pointerTo(const Type& pointee)` | Задає `kind = pointee.kind`, `isPtr = true`, `isRef = false`, `pointeeType = std::make_shared<Type>(pointee)` |
| `Type::referenceTo(const Type& referred)` | Задає `kind = referred.kind`, `isRef = true`, `isPtr = false`, `pointeeType = std::make_shared<Type>(referred)` |
| `isReference() const` | Повертає `isRef && pointeeType != nullptr` |
| `isValidReference() const` | Повертає `false` при `!isRef \|\| !pointeeType`; бере `referred = pointeeType->valueType()`; перевіряє `referred.kind != VOID && referred.kind != INVALID && !referred.isRef` |
| `valueType() const` | Рекурсивно розгортає `pointeeType->valueType()`, доки `isRef && pointeeType`; інакше повертає `*this` |
| `operator==` / `operator!=` | Порівнює `kind`, `isPtr`, `isRef`, наявність `pointeeType` і рекурсивно `*pointeeType == *other.pointeeType` |

**Важливий інваріант:** `Type::pointerTo(Type{INTEGER})` залишає зовнішньому вузлу `kind = INTEGER` *і* встановлює `isPtr = true`. Тому викликачі **завжди** повинні перевіряти `isPtr`/`isRef` до перевірки `kind` (наприклад, `analyzer::isVoid` явно перевіряє `!type.isPtr && !type.isRef`).

### 4.2 `tktype::typeToString(const Type&)`

- При `isPtr`: `"invalid pointer"`, якщо `!pointeeType`, інакше `"ptr " + typeToString(*pointeeType)`.
- При `isRef`: `"invalid reference"`, якщо `!pointeeType`, інакше `typeToString(*pointeeType) + "&"`.
- Інакше відображає `typekind`: `STRING → "string"`, `INTEGER → "int"`, `FLOAT → "float"`, `CHAR → "char"`, `BOOL → "bool"`, `VOID → "void"`, `NULLPTR → "nullptr"`, за замовчуванням `"invalid"`.

### 4.3 Матриця `tktype::isCompatible(expected, actual)`

| `expected` | `actual` | Результат |
|---|---|---|
| `ptr T` (`isPtr && !isRef && pointeeType`) | `nullptr` (`kind==NULLPTR && !isPtr && !isRef`) | `true` |
| `nullptr` | `ptr T` | `true` |
| `ptr T` | `ptr U` | Рекурсивно `isCompatible(T, U)` (`false`, якщо один із `pointeeType` порожній) |
| `T&` | `U&` | Рекурсивно `isCompatible(T, U)` (`false`, якщо один із `pointeeType` порожній) |
| `ptr T` | `T` або `T&` | `false` (розбіжність `isPtr`/`isRef`) |
| `T&` | `T` | `false` (за потреби викликач має застосувати `valueType()`) |
| `int` | `float` | `false` (неявних числових перетворень немає) |
| `ptr int` | `ptr void` | `false` (немає неявного перетворення `void*`) |
| `T` (примітив) | `U` (примітив) | `expected.kind == actual.kind` |

**Крайній випадок:** `isCompatible(Type{INVALID}, Type{INVALID})` повертає `true` через `expected.kind == actual.kind` у кінці функції! Викликачі повинні відфільтровувати `typekind::INVALID` до виклику `isCompatible`.

### 4.4 Складність

$O(d)$ за часом і глибиною стеку, де $d$ — глибина вкладеності вказівників/посилань.

## 5. Публічний API та інтерфейси

- `enum class typekind`
- `struct Type`
- `std::string tktype::typeToString(const Type& type)`
- `bool tktype::isCompatible(const Type& expected, const Type& actual)`

## 6. Приклади та сценарії використання

```cpp
Type i = Type{typekind::INTEGER};
Type pi = Type::pointerTo(i);       // "ptr int"
Type ppi = Type::pointerTo(pi);     // "ptr ptr int"
Type ri = Type::referenceTo(i);     // "int&"

bool ok1 = tktype::isCompatible(pi, Type{typekind::NULLPTR}); // true
bool ok2 = tktype::isCompatible(ri, i);                       // false
bool ok3 = tktype::isCompatible(ri.valueType(), i);           // true
```

## 7. Обмеження

- **Немає кваліфікатора `const` у `Type`:** константність зберігається лише у `symbol::isconst`, тому `ptr const int` не можна виразити.
- **Немає типу функції / вказівника на функцію в `typekind`.**
- **Немає користувацьких або агрегатних типів (структур, масивів).**
- **`INVALID == INVALID`:** `isCompatible` не відхиляє `typekind::INVALID`.
- **Помилка регістру `#include`:** `symbol.hxx` і `analyzer.hxx` підключають `"../Type/type.hxx"` та `"Type/type.hxx"` із великою `T`, хоча каталог має назву `type/`. На регістрозалежних ФС (Linux) це ламає компіляцію.

---

**Пов’язані матеріали:** [Індекс семантики](index.md) · [Символи та області видимості](symbols-and-scopes.md) · [Семантичний аналізатор](analyzer.md) · [Типи і модель пам’яті](../language/types-and-memory-model.md)
