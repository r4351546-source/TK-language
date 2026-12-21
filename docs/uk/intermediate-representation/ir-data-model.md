# Модель даних IR

**Мова:** Українська | [English](../../en/intermediate-representation/ir-data-model.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_ir_middleend/ir/ir.hxx`  
**Збірний заголовок:** `include/ir.hxx`

IR використовує плоску ціннісно-орієнтовану ієрархію володіння на базі `std::vector`. Віртуальні вузли, сирі вказівники між дочірніми об’єктами або інструкції SSA `PHI` відсутні.

## 2. Призначення та відповідальність

Забезпечити компактне автономне представлення програми в пам’яті для побудови через `IRBuilder` і подальшого використання у CFG, dataflow-аналізі та майбутніх проходах зниження й кодогенерації.

## 3. Архітектура

```mermaid
classDiagram
    class IRModule {
        +vector~IRFunction~ functions
    }
    class IRFunction {
        +string name
        +IRType returnType
        +vector~IRParameter~ parameters
        +vector~BasicBlock~ blocks
    }
    class IRParameter {
        +string name
        +IRType type
        +IRValue value
    }
    class BasicBlock {
        +vector~IRInstruction~ instructions
    }
    class IRInstruction {
        +IRcode opcode
        +optional~IRValue~ result
        +vector~IRValue~ operands
        +vector~uint32_t~ targets
        +optional~IRConst~ constant
        +string callee
    }
    class IRValue {
        +uint64_t id
        +IRType type
    }
    IRModule *-- IRFunction
    IRFunction *-- IRParameter
    IRFunction *-- BasicBlock
    BasicBlock *-- IRInstruction
    IRInstruction o-- IRValue
```

## 4. Внутрішня реалізація

### 4.1 `IRType`

| Елемент | Значення | Дозволено в `IRConst`? | Дозволено в арифметиці? |
|---|---|---|---|
| `VOID` | Відсутність значення | Ні | Ні |
| `I8` | 8-бітне знакове ціле (`int8_t`) | Так | Так |
| `I16` | 16-бітне знакове ціле (`int16_t`) | Так | Так |
| `I32` | 32-бітне знакове ціле (`int32_t`) | Так | Так |
| `I64` | 64-бітне знакове ціле (`int64_t`) | Так | Так |
| `F32` | 32-бітне дробове (`float`) | Так | Так |
| `F64` | 64-бітне дробове (`double`) | Так | Так |
| `PTR` | Непрозорий нетипізований вказівник | Ні | Ні |

### 4.2 `IRConst`

```cpp
using IRConst = std::variant<int8_t, int16_t, int32_t, int64_t, float, double>;
```

### 4.3 Набір опкодів `IRcode` (13 інструкцій)

| Категорія | Опкод | `operands` | `result` | `targets` | `constant` | `callee` | Термінатор? |
|---|---|---|---|---|---|---|---|
| Арифметика | `ADD`, `SUB`, `MUL`, `DIV` | `[lhs, rhs]` (однаковий не-`VOID`, не-`PTR` тип) | `IRValue` (той самий тип) | порожній | `nullopt` | порожній | Ні |
| Пам’ять | `LOAD` | `[ptr]` (`PTR`) | `IRValue` (не-`VOID`) | порожній | `nullopt` | порожній | Ні |
| Пам’ять | `STORE` | `[ptr, val]` (`PTR`, не-`VOID`) | `nullopt` | порожній | `nullopt` | порожній | Ні |
| Купа | `ALLOC` | `[size]` (`I8`/`I16`/`I32`/`I64`) | `IRValue` (`PTR`) | порожній | `nullopt` | порожній | Ні |
| Купа | `FREE` | `[ptr]` (`PTR`) | `nullopt` | порожній | `nullopt` | порожній | Ні |
| Виклик | `CALL` | аргументи (не-`VOID`) | опціонально (тип повернення) | порожній | `nullopt` | назва функції | Ні |
| Термінатор | `RET` | `[]` або `[val]` | `nullopt` | порожній | `nullopt` | порожній | Так |
| Термінатор | `JMP` | порожній | `nullopt` | `[targetBlock]` | `nullopt` | порожній | Так |
| Термінатор | `BR` | `[cond]` (`I8`–`I64`) | `nullopt` | `[trueBlock, falseBlock]` | `nullopt` | порожній | Так |
| Константа | `CONST` | порожній | `IRValue` (не-`VOID`) | порожній | `IRConst` під `result.type` | порожній | Ні |

### 4.4 Правила володіння та стабільності

- Усі контейнери зберігають дані за значенням у `std::vector`.
- **Інвалідація вказівників:** додавання функцій до `IRModule::functions` може реалокувати вектор та інвалідувати раніше повернені `IRFunction*` (включно з `cfg::control_flow_graph::function`).
- **Адресація базових блоків:** блоки не мають поля `id`; ідентифікатором блоку є його 0-індекс у `IRFunction::blocks`.

## 5. Публічний API та інтерфейси

Усі типи розташовано в глобальному просторі імен у `compiler/tkc_ir_middleend/ir/ir.hxx`:
`IRConst`, `IRcode`, `IRType`, `IRValue`, `IRParameter`, `IRInstruction`, `BasicBlock`, `IRFunction`, `IRModule`.

## 6. Приклади та сценарії використання

Див. [IRBuilder](ir-builder.md) для прикладів створення модулів, функцій, блоків та інструкцій.

## 7. Обмеження

- **Немає опкодів порівняння, логічних операцій, приведення типів, GEP або `PHI`.**
- **Немає типу `I1` / `bool`:** `BR` вимагає цілочисельний тип `I8`–`I64`.
- **Нетипізовані вказівники:** `PTR` не зберігає тип об’єкта, на який вказує.
- **Немає представлення рядків, символів, глобальних змінних чи структур.**
- **Немає текстового принтера / серіалізатора чи парсера IR.**
- **Немає def-use ланцюжків для `IRValue`.**

---

**Пов’язані матеріали:** [Індекс IR](index.md) · [IRBuilder](ir-builder.md) · [Верифікація IR](ir-verification.md) · [CFG SAIR](../safetifier/sair/cfg-engine-and-builder.md)
