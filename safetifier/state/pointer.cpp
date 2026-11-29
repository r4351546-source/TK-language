#include "state/memory_state.h"
#include <utility>


bool MemoryState::bindPointer(VariableId variable, AllocationId allocation)
{
    if (!allocations.contains(allocation))
        return false;

    PointerInfo pointer;

    pointer.state = PointerState::VALID;
    pointer.targets.insert(allocation);

    pointers.insert_or_assign(variable, std::move(pointer));

    return true;
}

bool MemoryState::copyPointer(VariableId destination, VariableId source)
{
    auto it = pointers.find(source);

    if (it == pointers.end())
        return false;

    pointers.insert_or_assign(destination, it->second);

    return true;
}

void MemoryState::setNullPointer(VariableId variable)
{
    PointerInfo pointer;

    pointer.state = PointerState::NULLPTR;
    pointer.mayBeNull = true;

    pointers.insert_or_assign(variable, std::move(pointer));
}

const PointerInfo* MemoryState::getPointer(VariableId variable) const
{
    auto it = pointers.find(variable);

    if (it == pointers.end())
        return nullptr;

    return &it->second;
}


PointerState MemoryState::getPointerState(VariableId variable) const
{
    auto it = pointers.find(variable);

    if (it == pointers.end())
        return PointerState::UNKNOWN;

    const PointerInfo& pointer = it->second;

    if (pointer.targets.empty())
    {
        if (pointer.state == PointerState::NULLPTR)
            return PointerState::NULLPTR;

        return PointerState::UNKNOWN;
    }

    bool hasLive = false;
    bool hasFreed = false;

    for (AllocationId id : pointer.targets)
    {
        auto allocation = allocations.find(id);

        if (allocation == allocations.end())
            return PointerState::UNKNOWN;

        switch (allocation->second.state)
        {
            case AllocationState::LIVE:
                hasLive = true;
                break;

            case AllocationState::FREED:
                hasFreed = true;
                break;

            case AllocationState::MAYBE_FREED:
            case AllocationState::ESCAPED:
                return PointerState::UNKNOWN;
        }
    }

    if (hasLive && hasFreed)
        return PointerState::UNKNOWN;

    if (hasFreed)
        return PointerState::DANGLING;

    if (pointer.mayBeNull)
        return PointerState::UNKNOWN;

    if (hasLive)
        return PointerState::VALID;

    return PointerState::UNKNOWN;
}


