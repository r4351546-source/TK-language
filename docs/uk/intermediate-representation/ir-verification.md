# Верифікація IR

**Мова:** Українська | [English](../../en/intermediate-representation/ir-verification.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_ir_middleend/ir/ir.cxx`  
**Методи:** `IRBuilder::verifyBlock`, `IRBuilder::verifyFunction`, `IRBuilder::verifyModule`

Ці методи виконують структурну, типову та термінаторну перевірку побудованого IR без модифікації модуля.

## 2. Призначення та відповідальність

- **`verifyBlock`** перевіряє форму інструкцій, обмеження типів, розташування термінаторів і гарантує завершення блоку на `RET`, `JMP` або `BR`.
- **`verifyFunction`** перевіряє непорожність блоків, унікальність `IRValue::id` серед параметрів та результатів інструкцій, коректність цілей переходів і відповідність `RET` типу `function.returnType`.
- **`verifyModule`** перевіряє `module != nullptr`, унікальність непорожніх імен функцій, валідність кожної функції та міжпроцедурні сигнатури `CALL`.

## 3. Архітектура

```mermaid
flowchart TD
    VM["verifyModule()"] --> FNLOOP["для кожної IRFunction"]
    FNLOOP --> VF["verifyFunction(fn)"]
    VF --> VB["verifyBlock(block)"]
    VM --> CALLLOOP["другий прохід: перевірка callee, арності, типів аргументів і результату CALL"]
```

## 4. Внутрішня реалізація

### 4.1 Перевірки `verifyBlock(const BasicBlock&)`

- Відхиляє порожні блоки.
- Перевіряє інваріант `isLast`: `RET`, `JMP` і `BR` можуть бути **лише** останньою інструкцією, і остання інструкція **має** бути однією з цих трьох.
- Перевірки за опкодами:
  - `ADD`/`SUB`/`MUL`/`DIV`: 2 операнди однакового не-`VOID`/не-`PTR` типу, результат того ж типу, без `targets`/`constant`.
  - `LOAD`: 1 операнд `PTR`, не-`VOID` результат, без `targets`/`constant`.
  - `STORE`: 2 операнди (`PTR`, не-`VOID`), без результату/`targets`/`constant`.
  - `CALL`: непорожній `callee`, не-`VOID` операнди та опціональний результат, без `targets`/`constant`.
  - `RET`: остання інструкція, без результату/`targets`/`constant`, 0 або 1 не-`VOID` операнд.
  - `JMP`: остання інструкція, без результату/`operands`/`constant`, 1 ціль.
  - `BR`: остання інструкція, без результату/`constant`, 1 цілочисельний операнд (`I8`–`I64`), 2 цілі.
  - `CONST`: наявні результат і константа, без `operands`/`targets`, не-`VOID`, `isValidConstant(*constant, result->type)`.
  - **`default:` повертає `false`!**

### 4.2 Перевірений дефект 1 — `verifyBlock` відхиляє `ALLOC` і `FREE`

У `verifyBlock()` **відсутні** гілки `case IRcode::ALLOC:` та `case IRcode::FREE:`. Будь-який блок із `ALLOC` або `FREE` потрапляє у `default: return false;`, через що `verifyBlock()`, `verifyFunction()` та `verifyModule()` відхиляють кожну функцію, що виділяє або звільняє пам’ять.

### 4.3 Перевірений дефект 2 — недосяжний `switch` для `ALLOC`/`FREE` у `verifyFunction`

У `verifyFunction()` оператор `switch (instruction.opcode)` для перевірки `ALLOC` і `FREE` помилково вкладено **всередину** `if (instruction.opcode == IRcode::RET)`. Оскільки `opcode` не може одночасно дорівнювати `RET` і `ALLOC`/`FREE`, ці гілки є повністю недосяжним мертвим кодом.

### 4.4 Додаткові перевірки `verifyFunction`

- Використовує `std::unordered_set<uint64_t> definedValueIDs` для перевірки унікальності визначених ID у межах функції.
- Перевіряє, що кожна ціль переходу `< function.blocks.size()`.
- Перевіряє кількість і точний тип операнда `RET` відносно `function.returnType`.
- **Не** перевіряє, чи кожен використаний операнд був попередньо визначений (немає перевірки use-before-def / домінування).

### 4.5 Складність `verifyModule`

Нехай $F$ — кількість функцій, $I$ — загальна кількість інструкцій, $B$ — кількість блоків:
- Перевірка функцій: у середньому $O(I + B)$.
- Другий прохід перевірки `CALL`: лінійний пошук функції у `module->functions` для кожного виклику, тобто $O(C \cdot F)$, де $C$ — кількість інструкцій `CALL`.

## 5. Публічний API та інтерфейси

| Метод | Сигнатура |
|---|---|
| `verifyBlock` | `bool verifyBlock(const BasicBlock& block)` |
| `verifyFunction` | `bool verifyFunction(const IRFunction& function)` |
| `verifyModule` | `bool verifyModule()` |

## 6. Приклади та сценарії використання

```cpp
bool ok = builder.verifyModule(); // Повертає false, якщо будь-який блок містить ALLOC або FREE
```

## 7. Обмеження

- **Відхиляє `ALLOC` і `FREE`** у `verifyBlock()` (через `default:`).
- **Недосяжні перевірки `ALLOC`/`FREE`** всередині `if (instruction.opcode == IRcode::RET)` у `verifyFunction()`.
- **Немає перевірки SSA-домінування або use-before-def** (перевіряється лише коректність не-`VOID` типу операнда, а не факт його визначення).
- **Не перевіряється порожність `callee` для не-`CALL` опкодів:** інструкції з не-`CALL` опкодами і залишковим непорожнім `callee` не відхиляються.
- **Повертає лише `bool`** без повідомлення про причину чи індексу проблемного блоку/інструкції.

---

**Пов’язані матеріали:** [Модель даних IR](ir-data-model.md) · [IRBuilder](ir-builder.md) · [Перевірені проблеми](../development/verified-issues.md)
