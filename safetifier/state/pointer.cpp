#include "state/memory_state.h"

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

