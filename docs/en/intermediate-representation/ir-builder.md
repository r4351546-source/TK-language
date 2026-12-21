# IRBuilder

**Language:** English | [Українська](../../uk/intermediate-representation/ir-builder.md)

---

## 1. Introduction

**Location:** `compiler/tkc_ir_middleend/ir/{ir_methods.hxx, ir.cxx, alloc_free.cxx}`  
**CMake target:** `tkc_ir`

`IRBuilder` attaches to an existing `IRModule&` via a non-owning pointer and manages function/block selection, monotonic `IRValue::id` allocation, typed instruction emission, and structural verification.

## 2. Purpose and Responsibilities

- Prevent `IRValue::id` collisions when resuming construction on a non-empty `IRModule`.
- Enforce open-block discipline (no instructions emitted after `RET`, `JMP`, or `BR`).
- Validate operand counts and types eagerly on emission, throwing standard C++ exceptions on invalid requests.
- Provide thin typed wrappers (`emitBinary`, `emitLoad`, `emitStore`, `emitAlloc`, `emitFree`, `emitCall`, `emitReturn`, `emitJump`, `emitBranch`, `emitconst`).

## 3. Architecture

Internal cursor state:
- `IRModule* module` (non-owning)
- `size_t currentFunction = SIZE_MAX`
- `size_t currentBlock = SIZE_MAX`
- `uint64_t nextValueID = 0`
- `uint32_t nextBlockID = 0` *(initialized, never read or incremented)*

### 3.1 Value ID Reservation on Construction

The constructor scans every existing `IRFunction` in `module`:
- Reserves `parameter.value.id + 1` for all parameters.
- Reserves `instruction.result->id + 1` for all instruction results.
- Reserves `operand.id + 1` for all instruction operands.
- Saturates at `std::numeric_limits<uint64_t>::max()` without wrapping.

## 4. Internal Implementation

### 4.1 Function and Block Management

| Method | Behavior & preconditions |
|---|---|
| `createFunction(name)` | Returns `nullptr` if `!module`, `name.empty()`, or duplicate name exists; appends `IRFunction`, sets `currentFunction`, creates initial entry block (`0`), returns pointer into `module->functions` |
| `findFunction(name)` | Linear scan over `module->functions`; returns `IRFunction*` or `nullptr` |
| `setCurrentFunction(name)` | Finds function, sets `currentFunction = function - module->functions.data()`, selects block `0` if present else `SIZE_MAX` |
| `createBlock()` | Appends `BasicBlock` to current function; ID equals previous `blocks.size()`; sets `currentBlock = blockID` |
| `setInsertPoint(blockID)` | Returns `false` if invalid function or `blockID >= blocks.size()`; else sets `currentBlock` |
| `getCurrentBlock()` | Returns `&function.blocks[currentBlock]` or `nullptr` |
| `createValue(type)` | Rejects `IRType::VOID` and `uint64_t` overflow; returns `{nextValueID++, type}` |

### 4.2 Emission Methods

| Method | Underlying path | Key validation |
|---|---|---|
| `emit(opcode, operands, resultType)` | Direct switch for `ADD`, `SUB`, `MUL`, `DIV`, `LOAD`, `STORE`, `ALLOC`, `FREE`, `RET` | Calls `ensureBlockOpen()`. Rejects `CALL`, `JMP`, `BR`, `CONST` with `invalid_argument("unsupported opcode in emit()")` |
| `emitBinary(op, lhs, rhs)` | Calls `emit(op, {lhs, rhs})` | Same non-`VOID`, non-`PTR` type |
| `emitLoad(addr, loadedType)` | Calls `emit(LOAD, {addr}, loadedType)` | `addr.type == PTR`, `loadedType != VOID` |
| `emitStore(addr, val)` | Calls `emit(STORE, {addr, val})` | `addr.type == PTR`, `val.type != VOID` |
| `emitAlloc(size)` (`alloc_free.cxx`) | Calls `emit(ALLOC, {size}, IRType::PTR)` | `size` must be `I8`/`I16`/`I32`/`I64`; returns `PTR` |
| `emitFree(pointer)` (`alloc_free.cxx`) | Calls `emit(FREE, {pointer})` | `pointer.type == PTR`; no result |
| `emitCall(fnName, args)` | Direct push (bypasses `emit()`) | Checks `ensureBlockOpen()`, callee exists in module, arg count & exact types match, no `VOID` args; creates result if callee non-`VOID` |
| `emitReturn(optVal)` | Checks function return type, calls `emit(RET, ...)` | `VOID` forbids value; non-`VOID` requires matching type |
| `emitJump(targetBlock)` | Direct push | Checks target in bounds and block not terminated; sets `targets = {targetBlock}` |
| `emitBranch(cond, tBlock, fBlock)` | Direct push | Checks both targets in bounds, `cond` is `I8`–`I64`, block not terminated; sets `targets = {tBlock, fBlock}` |
| `emitconst(value, type)` | Direct push | Checks `ensureBlockOpen()` and `isValidConstant(value, type)` (exact `std::variant` alternative match) |

### 4.3 `ensureBlockOpen()`

Throws `std::runtime_error` if no current block, or `std::logic_error("IRBuilder: BasicBlock already terminated")` if the last instruction is `RET`, `JMP`, or `BR`.

## 5. Public API and Interfaces

All methods listed above are declared `public` on `class IRBuilder` in `ir_methods.hxx`. Verification methods are documented in [IR Verification](ir-verification.md).

## 6. Examples and Usage Scenarios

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

## 7. Limitations

- **Pointer return hazard in `createFunction()`:** Subsequent `createFunction()` calls can reallocate `module->functions` and dangle previously returned `IRFunction*`.
- **No signature parameter on `createFunction()`:** Callers must manually populate `func->returnType` and `func->parameters`.
- **No `nextBlockID` usage:** Dead member field in `IRBuilder`.
- **Direct `emit()` omits `CALL`, `JMP`, `BR`, `CONST`** — callers must use the specialized methods.
- **No forward calls in `emitCall()`:** Callee must already exist in `module->functions`.
- **No `returnType` re-check in `createValue`** against `VOID` only (does not call `isValidIRType`).
- **Verification rejects `ALLOC`/`FREE`:** See [IR Verification](ir-verification.md).

---

**Related:** [IR Data Model](ir-data-model.md) · [IR Verification](ir-verification.md) · [SAIR Index](../safetifier/sair/index.md)
