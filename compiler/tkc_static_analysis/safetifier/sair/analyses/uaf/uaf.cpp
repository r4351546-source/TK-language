#include "uaf_methods.h"
#include "safetifier/sair/analyses/uaf/uaf_state.h"
#include <algorithm>
#include <iostream>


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



UAFResult analyzeUAF::analyzePointer(
    VariableId id,
    const MemoryState& state
) const
{
    const PointerInfo* pointer = state.getPointer(id);

    if (pointer == nullptr)
        return UAFResult::UNKNOWN;

    if (pointer->state == PointerState::NULLPTR)
        return UAFResult::SAFE;

    if (pointer->state == PointerState::DANGLING)
        return UAFResult::USE_AFTER_FREE;

    if (
        pointer->state != PointerState::VALID ||
        pointer->targets.empty()
    )
        return UAFResult::UNKNOWN;

    bool hasLive = false;
    bool hasFreed = false;
    bool hasMaybeFreed = false;
    bool hasUnknown = false;

    for (AllocationId allocationId : pointer->targets)
    {
        auto it = state.allocations.find(allocationId);

        if (it == state.allocations.end())
        {
            hasUnknown = true;
            continue;
        }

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
                hasUnknown = true;
                break;
        }
    }

    if (hasFreed || hasMaybeFreed)
    {
        if (
            !hasLive &&
            !hasUnknown &&
            !hasMaybeFreed &&
            !pointer->mayBeNull
        )
            return UAFResult::USE_AFTER_FREE;

        return UAFResult::POSSIBLE_UAF;
    }

    if (hasUnknown)
        return UAFResult::UNKNOWN;

    if (hasLive)
        return UAFResult::SAFE;

    return UAFResult::UNKNOWN;
}

UAFResult analyzeUAF::analyzeInstruction(
    const IRInstruction& instruction,
    const MemoryState& state
) const
{
    switch (instruction.opcode)
    {
        case IRcode::LOAD:
        {
            if (
                instruction.operands.size() != 1 ||
                instruction.operands[0].type != IRType::PTR
            )
                return UAFResult::UNKNOWN;

            const VariableId pointerId =
                instruction.operands[0].id;

            return analyzePointer(pointerId, state);
        }

        case IRcode::STORE:
        {
            if (
                instruction.operands.size() != 2 ||
                instruction.operands[0].type != IRType::PTR
            ) {
                return UAFResult::UNKNOWN;

            const VariableId pointerId =
                instruction.operands[0].id;

            return analyzePointer(pointerId, state);
            }
        }

        case IRcode::CALL:
        {
            for (const IRValue& operand : instruction.operands)
            {
                if (operand.type != IRType::PTR) {
                    continue;

                return UAFResult::UNKNOWN;
                }
            }

            return UAFResult::SAFE;
        }

        default:
            return UAFResult::SAFE;
    }
}


UAFResult analyzeUAF::analyzeReturn(
    const IRInstruction &instruction,
    const MemoryState &state
) const 
{
if(instruction.opcode != IRcode::RET) {
    return UAFResult::UNKNOWN;
}

if(instruction.operands.empty()) {
    return UAFResult::UNKNOWN;
}

if(instruction.operands.size() > 1) {
    return UAFResult::UNKNOWN;
}

const auto operand = instruction.operands[0];

if(operand.type != IRType::PTR) {
    return UAFResult::SAFE;
}
const auto pointerState = state.getPointerState(operand.id);

switch(pointerState)
{

case PointerState::DANGLING: {
return UAFResult::USE_AFTER_FREE;
}

case PointerState::NULLPTR: {
return UAFResult::SAFE;
}

case PointerState::VALID: {
return UAFResult::SAFE;
}

case PointerState::UNKNOWN: {
return UAFResult::UNKNOWN;
}

default: {
    return UAFResult::UNKNOWN;
}
}

return UAFResult::UNKNOWN;
}


UAFResult analyzeUAF::analyzeFree(
    VariableId id, 
    const MemoryState &state
) const
{
    bool hasLive = false;
    bool hasFreed = false;
    bool hasMaybeFreed = false;
    bool hasUnknown = false;

    const auto pointerState = state.getPointerState(id);
    const auto pointer = state.getPointer(id);


    if(pointer == nullptr) {
        return UAFResult::UNKNOWN;
    }

    if(pointer->state == PointerState::NULLPTR) {
        return UAFResult::SAFE;
    }

    if(pointer->targets.empty()) {
        return UAFResult::UNKNOWN;
    }
    
   
    for (const auto allocationId : pointer->targets) {
    const auto it = state.allocations.find(allocationId);
    
    if (it == state.allocations.end()) {
    hasUnknown = true;
    continue;
    }

    const auto& allocation = it->second;

    if (!allocation.isHeap) {
    return UAFResult::UNKNOWN;
    }

    switch (allocation.state) {
    case AllocationState::LIVE:
        hasLive = true;
        //алокація ще існує
        break;

    case AllocationState::FREED:
        hasFreed = true;
        //aлокацію вже звільнили
        break;

    case AllocationState::MAYBE_FREED:
        hasMaybeFreed = true;
        //невідомо чи її вже звільнили
        break;

    case AllocationState::ESCAPED:
        hasUnknown = true;
        //aлокація вийшла за межі контролю аналізатора
        break;

    case AllocationState::UNKNOWN:
        hasUnknown = true;
        //cтан невідомий.
        break;
    }

    }

    if (hasLive && !hasFreed && !hasMaybeFreed && !hasUnknown) {
    return UAFResult::SAFE;
    }

    if (!hasLive && hasFreed && !hasMaybeFreed && !hasUnknown) {
    return UAFResult::DOUBLE_FREE;
    }

    else {
        return UAFResult::UNKNOWN;
    }


    return UAFResult::UNKNOWN;

}




std::vector<UAFResult> analyzeUAF::analyzeCall(
    const IRInstruction& instruction,
    const MemoryState& state
) const 
{
const auto opcode = instruction.opcode;
std::vector<UAFResult> results;

if(opcode != IRcode::CALL) {
    results.push_back(UAFResult::UNKNOWN);
    return results;
}

if(instruction.operands.size() == 0) {
    results.push_back(UAFResult::UNKNOWN);
    return results;
}

for(const auto& operand : instruction.operands) {
    if(operand.type != IRType::PTR) {
        continue;
    }

const auto pointerState = state.getPointerState(operand.id);

switch(pointerState) {
    case PointerState::DANGLING: {
        results.push_back(UAFResult::USE_AFTER_FREE);
        continue;
    }

    case PointerState::NULLPTR: {
        results.push_back(UAFResult::SAFE);
    }

    case PointerState::VALID: {
        results.push_back(UAFResult::SAFE);
    }

    default: {
        results.push_back(UAFResult::UNKNOWN);
    }

}

}
auto unknowns = std::count(results.begin(), results.end(), UAFResult::UNKNOWN);


return results;
}



