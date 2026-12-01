#pragma once 
#include "memory_state.h"
#include <vector>

class MemoryStateMerger {
public: 
    static MemoryState merge(const MemoryState& state1,
         const MemoryState& state2);

    static MemoryState merge(const std::vector<MemoryState>& states);

    static PointerInfo mergePointer(
        const PointerInfo& a,
        const PointerInfo& b
    );

    static PointerInfo mergePointer(
        const std::optional<PointerInfo>& a,
        const std::optional<PointerInfo>& b
    );

    static AllocationInfo mergeAllocation(
        const AllocationInfo& a,
        const AllocationInfo& b
    );

    static AllocationInfo mergeAllocation(
        const std::optional<AllocationInfo>& a,
        const std::optional<AllocationInfo>& b
    );
};

