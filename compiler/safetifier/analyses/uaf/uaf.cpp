#include "safetifier/analyses/uaf/uaf_metods.h"
#include "safetifier/analyses/uaf/uafState.h"


AllocationState analyzeUAF::getAllocationState(
    VariableId id
) const
{
    const PointerInfo* pointer = memory.getPointer(id);

    if (pointer == nullptr || pointer->targets.empty())
        return AllocationState::UNKNOWN;

    if (pointer->mayBeNull)
        return AllocationState::UNKNOWN;

    bool hasLive = false;
    bool hasFreed = false;
    bool hasMaybeFreed = false;

    for (AllocationId allocationId : pointer->targets)
    {
        auto it = memory.allocations.find(allocationId);

        if (it == memory.allocations.end())
            return AllocationState::UNKNOWN;

        switch (it->second.state)
        {
            case AllocationState::LIVE:
                hasLive = true;
                break;

            case AllocationState::FREED:
                hasFreed = true;
                break;

            case AllocationState::MAYBE_FREED:
                hasMaybeFreed = true;
                break;

            case AllocationState::ESCAPED:
            case AllocationState::UNKNOWN:
                return AllocationState::UNKNOWN;
        }
    }

    if (hasMaybeFreed || (hasLive && hasFreed))
        return AllocationState::MAYBE_FREED;

    if (hasFreed)
        return AllocationState::FREED;

    if (hasLive)
        return AllocationState::LIVE;

    return AllocationState::UNKNOWN;
}


bool analyzeUAF::checkDereference(VariableId id) {
    const PointerInfo* pointer = memory.getPointer(id);

    //вказівник не зареєстрований
    if (pointer == nullptr)
        return false;

    //нема жодної відомої цілі
    if (pointer->targets.empty())
        return false;

    //вказівник може бути nullptr
    if (pointer->mayBeNull)
        return false;

    //перевіряємо фактичний стан вказівника
    if (memory.getPointerState(id) != PointerState::VALID)
        return false;

    //усі можливі цілі мають бути LIVE
    return getAllocationState(id) == AllocationState::LIVE;
}

bool analyzeUAF::checkPointerUse(VariableId id) {
    const PointerInfo* pointer = memory.getPointer(id);
    if (pointer == nullptr)
        return false;

    if (pointer->state == PointerState::NULLPTR)
        return true;

    if (pointer->targets.empty())
        return false;

    if (memory.getPointerState(id) != PointerState::VALID)
        return false;

    return getAllocationState(id) == AllocationState::LIVE;
}

std::optional<AllocationId> analyzeUAF::resolvePointer(VariableId id) const {
    const PointerInfo* pointer = memory.getPointer(id);
    if (pointer == nullptr)
        return std::nullopt;

    if (pointer->targets.size() != 1)
        return std::nullopt;

    return *pointer->targets.begin();
}


