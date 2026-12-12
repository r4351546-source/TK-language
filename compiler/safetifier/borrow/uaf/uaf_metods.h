#pragma once 
#include "safetifier/state/memory_state.h"
#include "safetifier/CFG/engine/edge.h"

class analyzeUAF {
    private:
    MemoryState& memory;

    public:
    explicit analyzeUAF(MemoryState& memory) : memory(memory) {};
    AllocationState getAllocationState(AllocationId id) const;

    bool checkDereference(VariableId id);
    bool checkPointerUse(VariableId id);
    std::optional<AllocationId> resolvePointer(
        VariableId id
    ) const;

};