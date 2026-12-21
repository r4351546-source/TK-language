# IR Verification

**Language:** English | [Українська](../../uk/intermediate-representation/ir-verification.md)

---

## 1. Introduction

**Location:** `compiler/tkc_ir_middleend/ir/ir.cxx`  
**Methods:** `IRBuilder::verifyBlock`, `IRBuilder::verifyFunction`, `IRBuilder::verifyModule`

These methods perform structural, type, and terminator validation over constructed IR without modifying the module.

## 2. Purpose and Responsibilities

- **`verifyBlock`** validates instruction shapes, type constraints, terminator placement, and ensures the block ends with `RET`, `JMP`, or `BR`.
- **`verifyFunction`** verifies non-empty blocks, unique `IRValue::id` definitions across parameters and instructions, valid branch targets, and `RET` type agreement with `function.returnType`.
- **`verifyModule`** verifies non-null `module`, unique non-empty function names, per-function validity, and inter-procedural `CALL` signatures across the module.

## 3. Architecture

```mermaid
flowchart TD
    VM["verifyModule()"] --> FNLOOP["for each IRFunction"]
    FNLOOP --> VF["verifyFunction(fn)"]
    VF --> VB["verifyBlock(block)"]
    VM --> CALLLOOP["second pass: validate CALL callee, arity, arg types, return type"]
```

## 4. Internal Implementation

### 4.1 `verifyBlock(const BasicBlock&)` Checks

- Rejects empty blocks.
- Checks `isLast` invariant: `RET`, `JMP`, and `BR` may appear **only** as the last instruction, and the last instruction **must** be one of those three.
- Per-opcode checks:
  - `ADD`/`SUB`/`MUL`/`DIV`: 2 operands, matching non-`VOID`/non-`PTR` type, result matches operand type, no targets, no constant.
  - `LOAD`: 1 `PTR` operand, non-`VOID` result, no targets, no constant.
  - `STORE`: 2 operands (`PTR`, non-`VOID`), no result, no targets, no constant.
  - `CALL`: non-empty `callee`, non-`VOID` operands and optional result, no targets, no constant.
  - `RET`: last instruction, no result/targets/constant, 0 or 1 non-`VOID` operand.
  - `JMP`: last instruction, no result/operands/constant, 1 target.
  - `BR`: last instruction, no result/constant, 1 integer operand (`I8`–`I64`), 2 targets.
  - `CONST`: result and constant present, no operands/targets, non-`VOID`, `isValidConstant(*constant, result->type)`.
  - **`default:` returns `false`!**

### 4.2 Verified Defect 1 — `verifyBlock` Rejects `ALLOC` and `FREE`

There are **no** `case IRcode::ALLOC:` or `case IRcode::FREE:` branches in `verifyBlock()`. Any block containing `ALLOC` or `FREE` falls through to `default: return false;`, causing `verifyBlock()`, `verifyFunction()`, and `verifyModule()` to reject every heap-allocating function.

### 4.3 Verified Defect 2 — Dead `ALLOC`/`FREE` Switch Inside `verifyFunction`

Inside `verifyFunction()`, the `ALLOC` and `FREE` validation `switch (instruction.opcode)` is nested **inside** `if (instruction.opcode == IRcode::RET)`. Because `opcode` cannot simultaneously be `RET` and `ALLOC`/`FREE`, those cases are completely unreachable dead code.

### 4.4 `verifyFunction` Additional Checks

- Uses `std::unordered_set<uint64_t> definedValueIDs` to guarantee every parameter and instruction result defines a unique ID within the function.
- Checks every jump/branch `target < function.blocks.size()`.
- Checks `RET` operand count and exact type match against `function.returnType`.
- Does **not** verify that every operand ID was previously defined (no use-before-def / dominance check).

### 4.5 `verifyModule` Complexity

Let $F$ be the number of functions, $I$ total instructions, and $B$ total blocks:
- Function verification pass: $O(I + B)$ average.
- Second `CALL` validation pass: linearly searches `module->functions` for each `CALL` instruction, yielding $O(C \cdot F)$ where $C$ is the number of `CALL` instructions.

## 5. Public API and Interfaces

| Method | Signature |
|---|---|
| `verifyBlock` | `bool verifyBlock(const BasicBlock& block)` |
| `verifyFunction` | `bool verifyFunction(const IRFunction& function)` |
| `verifyModule` | `bool verifyModule()` |

## 6. Examples and Usage Scenarios

```cpp
bool ok = builder.verifyModule(); // Returns false if any block uses ALLOC or FREE
```

## 7. Limitations

- **Rejects `ALLOC` and `FREE`** in `verifyBlock()` (returns `false` via `default:`).
- **Unreachable `ALLOC`/`FREE` checks** inside `if (instruction.opcode == IRcode::RET)` in `verifyFunction()`.
- **No SSA dominance or use-before-def check** (operand IDs are checked only for valid non-`VOID` types, not definition existence).
- **No `callee` empty check on `verifyBlock` vs non-`CALL` opcodes:** non-`CALL` instructions with stale non-empty `callee` strings are not rejected.
- **Returns bare `bool`** with no error message or offending block/instruction index.

---

**Related:** [IR Data Model](ir-data-model.md) · [IRBuilder](ir-builder.md) · [Verified Issues](../development/verified-issues.md)
