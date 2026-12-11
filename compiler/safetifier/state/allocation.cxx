#include "state/memory_state.h"

FreeResult MemoryState::freeAllocation(AllocationId id)
{
    auto it = allocations.find(id);

    if (it == allocations.end())
        return FreeResult::UNKNOWN_ALLOCATION;

    AllocationInfo& allocation = it->second;

    if (!allocation.isHeap)
        return FreeResult::NOT_HEAP;

    switch (allocation.state)
    {
        case AllocationState::LIVE:
        {
            allocation.state = AllocationState::FREED;
            allocation.owner = 0;

            return FreeResult::FREED;
        }

        case AllocationState::FREED:
            return FreeResult::DOUBLE_FREE;

        case AllocationState::MAYBE_FREED:
            return FreeResult::MAYBE_FREED;

        case AllocationState::ESCAPED:
            return FreeResult::UNKNOWN_STATE;
    }

    return FreeResult::UNKNOWN_STATE;
}