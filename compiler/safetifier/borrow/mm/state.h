#pragma once
#include "safetifier/state/memory_state.h"
#include <optional>
#include <unordered_map>

enum class BorrowKind {
SHARED,
MUTABLE
};

struct BorrowInfo {
    VariableId borrower;
    AllocationId target;
    BorrowKind kind = BorrowKind::SHARED;
    std::optional<VariableId> origin;
    /* std::optional<VariableId> origin
     * якщо змінна mutable(BorrowKind::MUTABLE) то буде зберігатися ID головної змінної щоб її стан 
     * можна було зберігати
     */
};

struct borrowState {
    std::unordered_map<VariableId, BorrowInfo> borrows;
};

struct state {
    MemoryState Memory;
    borrowState borrow;
};