#pragma once
#include <cstdint>
#include <vector>
#include <memory>
#include "safetifier/state/memory_state.h"
#include "safetifier/state/memory_state_merging.h"


namespace cfg {
using blockId = std::uint64_t;

struct memory_state {
    MemoryState state;
};

};

struct basic_block {
cfg::blockId id;
std::vector<std::unique_ptr<basic_block>> successors;
std::vector<std::unique_ptr<basic_block>> predecessors;
};

