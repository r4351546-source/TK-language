#pragma once
#include "safetifier/state/memory_state.h"
#include "safetifier/CFG/engine/edge.h"

enum class UAFResult {
    SAFE,
    USE_AFTER_FREE,
    POSSIBLE_UAF,
    UNKNOWN
};


struct FreeInfo {
    cfg::blockId block;
};



