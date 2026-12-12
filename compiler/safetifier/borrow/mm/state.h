#pragma once
#include "safetifier/state/memory_state.h"
#include <cstdint>
#include <optional>
#include <unordered_map>

using objectID = uint64_t;

struct state {
std::optional<PointerInfo> ptrState;
AllocationInfo info;
FreeResult res;
bool Borrowed;
bool Mutable;

std::optional<objectID> if_referenced;
 /* std::optional<objectID> if_referenced
  * у випадку якщо змінна посилається на інший об'єкт
  * зберігає стан об'єкту на який посилається щоб перш за все знати його стан 
  */

};

namespace mmstate {
    std::unordered_map<objectID, state> states;
};

