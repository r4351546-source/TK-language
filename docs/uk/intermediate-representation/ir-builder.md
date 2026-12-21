# IRBuilder

**Мова:** Українська | [English](../../en/intermediate-representation/ir-builder.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_ir_middleend/ir/{ir_methods.hxx, ir.cxx, alloc_free.cxx}`  
**Ціль CMake:** `tkc_ir`

`IRBuilder` прив’язується до існуючого `IRModule&` через вказівник без володіння та керує вибором функції/блоку, монотонним виділенням `IRValue::id`, типізованою емісією інструкцій і структурною верифікацією.

## 2. Призначення та відповідальність

- Запобігати колізіям `IRValue::id` при продовженні побудови в непорожньому `IRModule`.
- Дотримуватися правила відкритого блоку (жодної інструкції після `RET`, `JMP` або `BR`).
- Негайно валідувати кількість і типи операндів під час емісії, кидаючи стандартні винятки C++.
- Надавати типізовані методи (`emitBinary`, `emitLoad`, `emitStore`, `emitAlloc`, `emitFree`, `emitCall`, `emitReturn`, `emitJump`, `emitBranch`, `emitconst`).

## 3. Архітектура

Внутрішній стан курсора:
- `IRModule* module` (без володіння)
- `size_t currentFunction = SIZE_MAX`
- `size_t currentBlock = SIZE_MAX`
- `uint64_t nextValueID = 0`
- `uint32_t nextBlockID = 0` *(ініціалізується, ніде не читається і не змінюється)*

### 3.1 Резервування ID значень у конструкторі

Конструктор сканує кожну існуючу `IRFunction` у `module`:
- Резервує `parameter.value.id + 1` для всіх параметрів.
- Резервує `instruction.result->id + 1` для результатів інструкцій.
- Резервує `operand.id + 1` для операндів інструкцій.
- Насичується на `std::numeric_limits<uint64_t>::max()` без переповнення.

## 4. Внутрішня реалізація

### 4.1 Керування функціями та блоками

| Метод | Поведінка і передумови |
|---|---|
| `createFunction(name)` | Повертає `nullptr`, якщо `!module`, `name.empty()` або ім’я вже існує; додає `IRFunction`, задає `currentFunction`, створює початковий блок (`0`), повертає вказівник у `module->functions` |
| `findFunction(name)` | Лінійний пошук у `module->functions`; повертає `IRFunction*` або `nullptr` |
| `setCurrentFunction(name)` | Знаходить функцію, обчислює `currentFunction = function - module->functions.data()`, вибирає блок `0` або `SIZE_MAX` |
| `createBlock()` | Додає `BasicBlock` до поточної функції; ID дорівнює попередньому `blocks.size()`; встановлює `currentBlock = blockID` |
| `setInsertPoint(blockID)` | Повертає `false` при некоректній функції або `blockID >= blocks.size()` |
| `getCurrentBlock()` | Повертає `&function.blocks[currentBlock]` або `nullptr` |
| `createValue(type)` | Відхиляє `IRType::VOID` і переповнення `uint64_t`; повертає `{nextValueID++, type}` |

### 4.2 Методи емісії

| Метод | Внутрішній шлях | Ключова перевірка |
|---|---|---|
| `emit(opcode, operands, resultType)` | Прямий `switch` для `ADD`, `SUB`, `MUL`, `DIV`, `LOAD`, `STORE`, `ALLOC`, `FREE`, `RET` | Викликає `ensureBlockOpen()`. Відхиляє `CALL`, `JMP`, `BR`, `CONST` із `invalid_argument` |
| `emitBinary(op, lhs, rhs)` | Викликає `emit(op, {lhs, rhs})` | Однаковий не-`VOID`, не-`PTR` тип |
| `emitLoad(addr, loadedType)` | Викликає `emit(LOAD, {addr}, loadedType)` | `addr.type == PTR`, `loadedType != VOID` |
| `emitStore(addr, val)` | Викликає `emit(STORE, {addr, val})` | `addr.type == PTR`, `val.type != VOID` |
| `emitAlloc(size)` (`alloc_free.cxx`) | Викликає `emit(ALLOC, {size}, IRType::PTR)` | `size` — `I8`/`I16`/`I32`/`I64`; повертає `PTR` |
| `emitFree(pointer)` (`alloc_free.cxx`) | Викликає `emit(FREE, {pointer})` | `pointer.type == PTR`; без результату |
| `emitCall(fnName, args)` | Пряме додавання | `ensureBlockOpen()`, існування функції, збіг кількості/типів аргументів, без `VOID` |
| `emitReturn(optVal)` | Перевірка типу повернення + `emit(RET, ...)` | Для `VOID` без значення; для не-`VOID` точний збіг типу |
| `emitJump(targetBlock)` | Пряме додавання | Ціль у межах масиву, блок не завершений; `targets = {targetBlock}` |
| `emitBranch(cond, tBlock, fBlock)` | Пряме додавання | Обидві цілі в межах, `cond` — `I8`–`I64`, блок не завершений |
| `emitconst(value, type)` | Пряме додавання | `ensureBlockOpen()` і `isValidConstant(value, type)` (точна альтернатива `std::variant`) |

### 4.3 `ensureBlockOpen()`

Кидає `std::runtime_error`, якщо немає поточного блоку, або `std::logic_error("IRBuilder: BasicBlock already terminated")`, якщо остання інструкція — `RET`, `JMP` або `BR`.

## 5. Публічний API та інтерфейси

Усі методи оголошено як `public` у `class IRBuilder` (`ir_methods.hxx`). Верифікаційні методи описано у [Верифікація IR](ir-verification.md).

## 6. Приклади та сценарії використання

```cpp
IRModule mod;
IRBuilder b(mod);
IRFunction* f = b.createFunction("alloc_demo");
f->returnType = IRType::I32;

IRValue sz  = b.emitconst(int64_t{4}, IRType::I64);
IRValue ptr = b.emitAlloc(sz);
IRValue val = b.emitconst(int32_t{42}, IRType::I32);
b.emitStore(ptr, val);
IRValue out = b.emitLoad(ptr, IRType::I32);
b.emitFree(ptr);
b.emitReturn(out);
```

## 7. Обмеження

- **Ризик інвалідації вказівника з `createFunction()`:** подальші виклики можуть реалокувати `module->functions`.
- **Немає параметра сигнатури в `createFunction()`:** `returnType` і `parameters` потрібно заповнювати вручну.
- **Невикористовуване поле `nextBlockID`.**
- **`emit()` не обробляє `CALL`, `JMP`, `BR`, `CONST`** — потрібно викликати спеціалізовані методи.
- **Немає випереджальних викликів в `emitCall()`:** викликаєма функція вже має бути в `module->functions`.
- **`createValue` перевіряє лише `IRType::VOID`** і не викликає `isValidIRType`.
- **Верифікація відхиляє `ALLOC`/`FREE`:** див. [Верифікація IR](ir-verification.md).

---

**Пов’язані матеріали:** [Модель даних IR](ir-data-model.md) · [Верифікація IR](ir-verification.md) · [Індекс SAIR](../safetifier/sair/index.md)
