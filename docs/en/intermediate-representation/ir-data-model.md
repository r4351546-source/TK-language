# IR Data Model

**Language:** English | [Українська](../../uk/intermediate-representation/ir-data-model.md)

---

## 1. Introduction

**Location:** `compiler/tkc_ir_middleend/ir/ir.hxx`  
**Umbrella header:** `include/ir.hxx`

The IR uses a flat, value-oriented ownership hierarchy backed by `std::vector`. There are no virtual AST-like nodes, no raw internal child pointers, and no SSA `PHI` instructions yet.

## 2. Purpose and Responsibilities

Provide a compact, self-contained in-memory program representation suitable for construction by `IRBuilder` and consumption by CFG construction, dataflow analysis, and future lowering/backend passes.

## 3. Architecture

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

## 4. Internal Implementation

### 4.1 `IRType`

| Enumerator | Meaning | Allowed in `IRConst`? | Allowed as arithmetic operand? |
|---|---|---|---|
| `VOID` | No value | No | No |
| `I8` | 8-bit signed integer (`int8_t`) | Yes | Yes |
| `I16` | 16-bit signed integer (`int16_t`) | Yes | Yes |
| `I32` | 32-bit signed integer (`int32_t`) | Yes | Yes |
| `I64` | 64-bit signed integer (`int64_t`) | Yes | Yes |
| `F32` | 32-bit float (`float`) | Yes | Yes |
| `F64` | 64-bit double (`double`) | Yes | Yes |
| `PTR` | Opaque untyped pointer | No | No |

### 4.2 `IRConst`

```cpp
using IRConst = std::variant<int8_t, int16_t, int32_t, int64_t, float, double>;
```

### 4.3 `IRcode` Opcode Set (13 Opcodes)

| Category | Opcode | `operands` | `result` | `targets` | `constant` | `callee` | Terminator? |
|---|---|---|---|---|---|---|---|
| Arithmetic | `ADD`, `SUB`, `MUL`, `DIV` | `[lhs, rhs]` (same non-`VOID`, non-`PTR` type) | `IRValue` (same type) | empty | `nullopt` | empty | No |
| Memory | `LOAD` | `[ptr]` (`PTR`) | `IRValue` (non-`VOID`) | empty | `nullopt` | empty | No |
| Memory | `STORE` | `[ptr, val]` (`PTR`, non-`VOID`) | `nullopt` | empty | `nullopt` | empty | No |
| Heap | `ALLOC` | `[size]` (`I8`/`I16`/`I32`/`I64`) | `IRValue` (`PTR`) | empty | `nullopt` | empty | No |
| Heap | `FREE` | `[ptr]` (`PTR`) | `nullopt` | empty | `nullopt` | empty | No |
| Call | `CALL` | args (non-`VOID`) | optional (matches callee return) | empty | `nullopt` | callee name | No |
| Terminator | `RET` | `[]` or `[val]` | `nullopt` | empty | `nullopt` | empty | Yes |
| Terminator | `JMP` | empty | `nullopt` | `[targetBlock]` | `nullopt` | empty | Yes |
| Terminator | `BR` | `[cond]` (`I8`–`I64`) | `nullopt` | `[trueBlock, falseBlock]` | `nullopt` | empty | Yes |
| Constant | `CONST` | empty | `IRValue` (non-`VOID`) | empty | `IRConst` matching `result.type` | empty | No |

### 4.4 Ownership and Stability Rules

- All containers are value-stored `std::vector`s.
- **Pointer invalidation:** Adding functions to `IRModule::functions` may reallocate the vector and invalidate `IRFunction*` pointers returned earlier (including `cfg::control_flow_graph::function`).
- **Basic-block addressing:** Blocks have no explicit `id` field; their block ID is their 0-based index in `IRFunction::blocks`.

## 5. Public API and Interfaces

All types live in the global namespace inside `compiler/tkc_ir_middleend/ir/ir.hxx`:
`IRConst`, `IRcode`, `IRType`, `IRValue`, `IRParameter`, `IRInstruction`, `BasicBlock`, `IRFunction`, `IRModule`.

## 6. Examples and Usage Scenarios

See [IRBuilder](ir-builder.md) for constructing modules, functions, blocks, and instructions.

## 7. Limitations

- **No comparison / logical / cast / GEP / `PHI` opcodes.**
- **No `I1` / boolean type:** `BR` requires integer `I8`–`I64`.
- **Untyped pointers:** `PTR` carries no pointee type metadata.
- **No string/char/global-variable/struct representations.**
- **No text printer / serializer or parser for IR.**
- **No `IRValue` def-use chains.**

---

**Related:** [IR Index](index.md) · [IRBuilder](ir-builder.md) · [IR Verification](ir-verification.md) · [SAIR CFG](../safetifier/sair/cfg-engine-and-builder.md)
