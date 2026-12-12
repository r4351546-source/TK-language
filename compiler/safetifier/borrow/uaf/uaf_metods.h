#pragma once 
#include "safetifier/state/memory_state.h"
#include "safetifier/CFG/engine/edge.h"

class analyze {
    public:
    void trackAllocation(AllocationId id);
    void trackDeallocation(AllocationId id, cfg::blockId block);
    AllocationState getAllocationState(AllocationId id);

    bool checkDereference(VariableId id);
    bool checkPointerUse(VariableId id);
    bool checkDereference(VariableId id);
    std::optional<AllocationId> resolvePointer(
        VariableId id
    ) const;

};