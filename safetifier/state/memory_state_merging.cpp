#include "memory_state_merging.h"

#include <algorithm>
#include <utility>

AllocationInfo MemoryStateMerger::mergeAllocation(
    const AllocationInfo& a,
    const AllocationInfo& b
) {
    AllocationInfo merged = a;

    if (a.state == b.state) {
        merged.state = a.state;
    } else if (a.state == AllocationState::ESCAPED ||
               b.state == AllocationState::ESCAPED) {
        merged.state = AllocationState::ESCAPED;
    } else {
        merged.state = AllocationState::MAYBE_FREED;
    }

    merged.owner = (a.owner == b.owner) ? a.owner : 0;
    merged.isHeap = a.isHeap && b.isHeap;

    return merged;
}

AllocationInfo MemoryStateMerger::mergeAllocation(
    const std::optional<AllocationInfo>& a,
    const std::optional<AllocationInfo>& b
) {
    if (a && b) {
        return mergeAllocation(*a, *b);
    }
    if (a) {
        return *a;
    }
    if (b) {
        return *b;
    }

    return AllocationInfo{};
}

PointerInfo MemoryStateMerger::mergePointer(
    const PointerInfo& a,
    const PointerInfo& b
) {
    PointerInfo merged;

    if (a.state == b.state) {
        merged.state = a.state;
    } else {
        merged.state = PointerState::UNKNOWN;
    }

    merged.targets = a.targets;
    merged.targets.insert(b.targets.begin(), b.targets.end());
    merged.mayBeNull = a.mayBeNull || b.mayBeNull;

    if (a.state == PointerState::NULLPTR ||
        b.state == PointerState::NULLPTR) {
        merged.mayBeNull = true;
    }

    return merged;
}

PointerInfo MemoryStateMerger::mergePointer(
    const std::optional<PointerInfo>& a,
    const std::optional<PointerInfo>& b
) {
    if (a && b) {
        return mergePointer(*a, *b);
    }
    if (a) {
        return *a;
    }
    if (b) {
        return *b;
    }

    return PointerInfo{};
}

MemoryState MemoryStateMerger::merge(
    const MemoryState& state1,
    const MemoryState& state2
) {
    MemoryState mergedState;
    mergedState.nextAllocationId =
        std::max(state1.nextAllocationId, state2.nextAllocationId);

    
    for (const auto& [id, info] : state1.allocations) {
        auto it = state2.allocations.find(id);

        if (it != state2.allocations.end()) {
            mergedState.allocations[id] =
                mergeAllocation(info, it->second);
        } else {
            mergedState.allocations[id] =
                mergeAllocation(info, std::nullopt);
        }
    }

   
    for (const auto& [id, info] : state2.allocations) {
        if (state1.allocations.find(id) == state1.allocations.end()) {
            mergedState.allocations[id] =
                mergeAllocation(std::nullopt, info);
        }
    }

    
    for (const auto& [var, info] : state1.pointers) {
        auto it = state2.pointers.find(var);

        if (it != state2.pointers.end()) {
            mergedState.pointers[var] =
                mergePointer(info, it->second);
        } else {
            mergedState.pointers[var] =
                mergePointer(info, std::nullopt);
        }
    }

    for (const auto& [var, info] : state2.pointers) {
        if (state1.pointers.find(var) == state1.pointers.end()) {
            mergedState.pointers[var] =
                mergePointer(std::nullopt, info);
        }
    }

    return mergedState;
}


MemoryState MemoryStateMerger::merge(
    const std::vector<MemoryState>& states
) {
    if (states.empty()) {
        return MemoryState{};
    }

    MemoryState mergedState = states.front();

    for (size_t i = 1; i < states.size(); ++i) {
        mergedState = merge(mergedState, states[i]);
    }

    return mergedState;
}