# IR builder / Побудовник IR

## English

The IR layer defines a typed, source-independent representation. `IRModule` owns functions; each `IRFunction` stores parameters and ordered basic blocks; each block stores instructions. `IRValue` is an ID plus an `IRType`. This layer is infrastructure: there is currently no implemented AST-to-IR lowering pass or machine-code backend.

Implementation: `compiler/tkc_ir_middleend/ir/ir.hxx`, `ir_methods.hxx`, `ir.cxx`, and `alloc_free.cxx`.

### Builder state and construction

`IRBuilder` is attached to an `IRModule` by reference. It tracks the selected function and insertion block, and allocates value and block IDs. `createFunction()` creates a function and its initial block. `setCurrentFunction()` and `setInsertPoint()` select where subsequent instructions are emitted. Helpers create values, blocks, constants, arithmetic, loads/stores, calls, allocation/free, returns, jumps, and conditional branches.

Most emit operations validate operand counts and types, require an active insertion point, and prevent emission after a terminator. Arithmetic uses matching numeric operand types. Memory operations require pointer addresses; `ALLOC` takes an integer size and returns `PTR`; `FREE` consumes a `PTR`. Calls look up the callee in the module and validate arity and parameter types.

### Verification

`verifyBlock()`, `verifyFunction()`, and `verifyModule()` check structural consistency. Blocks must be terminated, terminators must be last, and control-flow targets must refer to existing blocks. Function returns and call signatures are checked against declared IR types. These checks validate the IR model; they do not generate target instructions.

### Current instruction and type model

IR types include `VOID`, signed integer widths `I8`–`I64`, `F32`, `F64`, and `PTR`. Opcodes include arithmetic, `LOAD`, `STORE`, `ALLOC`, `FREE`, `CALL`, `RET`, `JMP`, `BR`, and `CONST`. Constants currently use integer and floating-point C++ variants.

## Українською

Рівень IR визначає типізоване представлення, незалежне від синтаксису джерела. `IRModule` володіє функціями; кожна `IRFunction` зберігає параметри й упорядковані базові блоки, а блок — інструкції. `IRValue` складається з ID і `IRType`. Це інфраструктура: перетворення AST в IR і бекенда машинного коду наразі немає.

Реалізація: `compiler/tkc_ir_middleend/ir/ir.hxx`, `irfuncs.hxx`, `ir.cxx` та `allocfree.cxx`.

### Стан builder-а та побудова

`IRBuilder` прив'язується до `IRModule` за посиланням. Він зберігає вибрану функцію й точку вставки, а також призначає ID значень і блоків. `createFunction()` створює функцію з початковим блоком. `setCurrentFunction()` і `setInsertPoint()` визначають, куди додаватимуться інструкції. Допоміжні методи створюють значення, блоки, константи, арифметику, читання/запис, виклики, алокацію/звільнення, повернення, переходи й умовні гілки.

Більшість emit-операцій перевіряє кількість і типи операндів, вимагає активну точку вставки та забороняє додавати інструкції після термінатора. Арифметика вимагає узгоджені числові типи. Операції пам'яті вимагають адресу-вказівник; `ALLOC` приймає цілий розмір і повертає `PTR`; `FREE` споживає `PTR`. Виклики шукають функцію в модулі та перевіряють кількість і типи параметрів.

### Валідація

`verifyBlock()`, `verifyFunction()` і `verifyModule()` перевіряють структурну узгодженість. Блок має завершуватися термінатором, термінатор має бути останнім, а цілі переходів мають посилатися на наявні блоки. Повернення й сигнатури викликів звіряються з IR-типами. Ці перевірки валідовують модель IR, але не генерують машинні інструкції.

### Поточна модель інструкцій і типів

IR-типи: `VOID`, знакові цілі `I8`–`I64`, `F32`, `F64` і `PTR`. Опкоди: арифметика, `LOAD`, `STORE`, `ALLOC`, `FREE`, `CALL`, `RET`, `JMP`, `BR` і `CONST`. Константи наразі представлені варіантами C++ для цілих чисел і floating-point.
