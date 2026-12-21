# Borrow Model (Scaffolding)

**Language:** English | [Українська](../../uk/safetifier/borrow-model.md)

---

## 1. Introduction

**Location:** `compiler/tkc_static_analysis/safetifier/borrow/MemoryModel/state.h`  
**Build status:** **Not** added to any `CMakeLists.txt` target.

This header defines minimal data structures intended to model shared and mutable borrows alongside `MemoryState`. No algorithms, transfer functions, merge rules, or diagnostic checks exist yet.

## 2. Purpose and Responsibilities

Provide placeholder types linking a borrower `VariableId` to a target `AllocationId`, borrow kind (`SHARED` or `MUTABLE`), and optional origin `VariableId`.

## 3. Architecture

```mermaid
classDiagram
    class state {
        +MemoryState Memory
        +borrowState borrow
    }
    class borrowState {
        +unordered_map~VariableId, BorrowInfo~ borrows
    }
    class BorrowInfo {
        +VariableId borrower
        +AllocationId target
        +BorrowKind kind
        +optional~VariableId~ origin
    }
    state *-- MemoryState
    state *-- borrowState
    borrowState *-- BorrowInfo
```

## 4. Internal Implementation

```cpp
enum class BorrowKind { SHARED, MUTABLE };

struct BorrowInfo {
    VariableId borrower;
    AllocationId target;
    BorrowKind kind = BorrowKind::SHARED;
    std::optional<VariableId> origin;
};

struct borrowState {
    std::unordered_map<VariableId, BorrowInfo> borrows;
};

struct state {
    MemoryState Memory;
    borrowState borrow;
};
```

As noted in the file's Ukrainian comment, `origin` is intended to store the main variable's ID when `kind == BorrowKind::MUTABLE` so its state can be tracked/restored.

## 5. Public API and Interfaces

Only the header structs/enum above exist. There are no methods, `.cpp`/`.cxx` files, or callers anywhere in the repository.

## 6. Examples and Usage Scenarios

No runnable borrow-analysis pass exists yet.

## 7. Limitations

- **Header-only scaffolding:** Not built, tested, or referenced by `sair/`, `state/`, `semantic/`, or `include/sair.hxx`.
- **Single active borrow per variable:** `std::unordered_map<VariableId, BorrowInfo>` maps each borrower to at most one `BorrowInfo`.
- **No borrow-checking rules:** No aliasing/exclusivity enforcement, lifetime checking, or state-merging implementation exists.

---

**Related:** [Safetifier Index](index.md) · [Memory State](memory-state.md) · [Memory State Merging](memory-state-merging.md)
