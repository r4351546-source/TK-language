# Intermediate Representation (`compiler/tkc_ir_middleend/`)

**Language:** English | [Українська](../../uk/intermediate-representation/index.md)

---

## 1. Purpose

`tkc_ir_middleend` defines a representation-independent, basic-block IR with explicit typed values (`IRValue`), control-flow terminators (`JMP`, `BR`, `RET`), explicit memory/heap instructions (`LOAD`, `STORE`, `ALLOC`, `FREE`), a stateful construction API (`IRBuilder`), and structural verification.

It has **no** dependency on `tkc_frontend` or `tkc_static_analysis/semantic`. It is consumed by `safetifier/sair/`.

## 2. Documents in This Section

| Document | Primary source files |
|---|---|
| [IR Data Model](ir-data-model.md) | `ir/ir.hxx` |
| [IRBuilder](ir-builder.md) | `ir/ir_methods.hxx`, `ir/ir.cxx`, `ir/alloc_free.cxx` |
| [IR Verification](ir-verification.md) | `verifyBlock`, `verifyFunction`, `verifyModule` in `ir/ir.cxx` |

**CMake target:** `tkc_ir`  
**Umbrella header:** `include/ir.hxx`

---

**Related:** [Documentation Index](../index.md) · [Architecture](../architecture/index.md) · [SAIR Index](../safetifier/sair/index.md)
