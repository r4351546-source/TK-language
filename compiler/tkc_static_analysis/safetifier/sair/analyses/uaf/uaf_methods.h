#pragma once
#include "safetifier/sair/analyses/uaf/uaf_state.h"
#include "safetifier/state/memory_state.h"
#include "safetifier/sair/cfg/engine/edge.hxx"
#include "ir/ir.hxx"
#include <string>

class analyzeUAF {
    private:
    MemoryState& memory;
    enum class messtype {
        WARNING,
        ERROR
    };

    UAFResult analyzePointer(
        VariableId id,
        const MemoryState& state
    ) const;

    public:
    explicit analyzeUAF(MemoryState& memory) : memory(memory) {};
    AllocationState getAllocationState(AllocationId id) const;

    bool checkDereference(VariableId id);
    bool checkPointerUse(VariableId id);
    std::optional<AllocationId> resolvePointer(
        VariableId id
    ) const;
    UAFResult analyzeInstruction(
        const IRInstruction& instruction,
         const MemoryState& state) const;
    
    UAFResult analyzeFree(
        VariableId id,
        const MemoryState& state
    ) const;

    std::vector<UAFResult> analyzeCall(
    const IRInstruction& instruction,
    const MemoryState& state
    ) const;

    UAFResult analyzeReturn(
    const IRInstruction& instruction,
    const MemoryState& state
    ) const;
    
};