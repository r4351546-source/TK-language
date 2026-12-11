#include "safetifier/CFG/analysis/cfg.h"
#include <algorithm>
#include <stdexcept>
#include <utility>


MemoryState dataflowAnalysis::transferInstruction(
    const IRInstruction& instruction,
    const MemoryState& state
) {
    MemoryState nextState = state;

    switch (instruction.opcode)
    {
        case IRcode::ALLOC:
        {
            if (
                !instruction.result.has_value() ||
                instruction.result->type != IRType::PTR ||
                instruction.operands.size() != 1
            ) {
                break;
            }

            const VariableId pointerId =
                instruction.result->id;

            const AllocationId allocationId =
                nextState.createAllocation();

            nextState.bindPointer(
                pointerId,
                allocationId
            );

            auto allocation =
                nextState.allocations.find(allocationId);

            if (allocation != nextState.allocations.end())
            {
                allocation->second.owner = pointerId;
            }

            break;
        }

        case IRcode::FREE:
        {
            if (
                instruction.operands.size() != 1 ||
                instruction.operands[0].type != IRType::PTR
            ) {
                break;
            }

            const VariableId pointerId =
                instruction.operands[0].id;

            const PointerInfo* pointer =
                nextState.getPointer(pointerId);

            if (!pointer)
                break;

            if (pointer->state == PointerState::NULLPTR)
                break;

            if (pointer->targets.empty())
                break;

            //exact points-to information
            //exactly one allocation no possibility of nullptr
            if (
                pointer->targets.size() == 1 &&
                pointer->state == PointerState::VALID &&
                !pointer->mayBeNull
            ) {
                nextState.freeAllocation(
                    *pointer->targets.begin()
                );

                break;
            }

            //multiple possible targets
            //each allocation may have been freed
            for (AllocationId id : pointer->targets)
            {
                auto allocation =
                    nextState.allocations.find(id);

                if (allocation == nextState.allocations.end())
                    continue;

                if (
                    allocation->second.state ==
                    AllocationState::LIVE
                ) {
                    allocation->second.state =
                        AllocationState::MAYBE_FREED;
                }
            }

            break;
        }

        case IRcode::LOAD:
        {
            if (
                instruction.result.has_value() &&
                instruction.result->type == IRType::PTR
            ) {
                //the loaded pointers target is unknown
                //because MemoryState does not track memory contents

                nextState.pointers.insert_or_assign(
                    instruction.result->id,
                    PointerInfo{}
                );
            }

            break;
        }

        case IRcode::CALL:
        {
            if (
                instruction.result.has_value() &&
                instruction.result->type == IRType::PTR
            ) {
                
                nextState.pointers.insert_or_assign(
                    instruction.result->id,
                    PointerInfo{}
                );
            }

            break;
        }

        case IRcode::ADD:
        case IRcode::SUB:
        case IRcode::MUL:
        case IRcode::DIV:

        case IRcode::STORE:
        case IRcode::RET:

        case IRcode::JMP:
        case IRcode::BR:

        case IRcode::CONST:
        {
            //these operations do not currently modify
            //the tracked allocation or pointer state
            break;
        }
    }

    return nextState;
}



MemoryState dataflowAnalysis::transferBlock(
    const cfg::control_flow_graph& graph,
    const cfg::basic_block& block,
    const MemoryState& state
)
{
    if (graph.function == nullptr)
    {
        throw std::logic_error(
            "Dataflow: CFG has no associated IR function"
        );
    }

    auto blockIt = std::find_if(
        graph.blocks.begin(),
        graph.blocks.end(),
        [&block](const cfg::basic_block& current)
        {
            return current.id == block.id;
        }
    );

    if (blockIt == graph.blocks.end())
    {
        throw std::out_of_range(
            "Dataflow: basic block does not exist in CFG"
        );
    }

    if (block.id >= graph.function->blocks.size())
    {
        throw std::out_of_range(
            "Dataflow: CFG block ID has no corresponding IR block"
        );
    }

    const BasicBlock& irBlock =
        graph.function->blocks[block.id];


    MemoryState currentState = cloneState(state);

    for (const IRInstruction& instruction : irBlock.instructions)
    {
        currentState = transferInstruction(
            instruction,
            currentState
        );
    }

    return currentState;
}



MemoryState dataflowAnalysis::transferAllocation(
    const IRInstruction& instruction,
    const MemoryState& state
)
{
    MemoryState nextState = cloneState(state);

    if (instruction.opcode != IRcode::ALLOC)
        return nextState;

    if (!instruction.result.has_value())
        return nextState;

    const IRValue& result = instruction.result.value();

    if (result.type != IRType::PTR)
        return nextState;

    AllocationId allocationId = nextState.createAllocation();

    if (!nextState.bindPointer(result.id, allocationId))
        return nextState;

    auto allocation = nextState.allocations.find(allocationId);

    if (allocation != nextState.allocations.end())
        allocation->second.owner = result.id;

    return nextState;
}



MemoryState dataflowAnalysis::transferDeallocation(
    const IRInstruction& instruction,
    const MemoryState& state
)
{
    MemoryState newState = state;

    if (instruction.opcode != IRcode::FREE)
        return newState;

    if (instruction.operands.size() != 1)
        return newState;

    const IRValue& pointerValue =
        instruction.operands[0];

    if (pointerValue.type != IRType::PTR)
        return newState;

    const VariableId pointerID = pointerValue.id;

    const PointerInfo* pointer =
        state.getPointer(pointerID);

    if (!pointer)
        return newState;

    
    if (
        pointer->state == PointerState::NULLPTR &&
        pointer->targets.empty()
    )
    {
        return newState;
    }

    
    if (pointer->targets.empty())
        return newState;

    
    if (pointer->targets.size() == 1)
    {
        const AllocationId allocationID =
            *pointer->targets.begin();

        
        if (pointer->mayBeNull)
        {
            auto allocation =
                newState.allocations.find(allocationID);

            if (allocation != newState.allocations.end())
            {
                if (
                    allocation->second.state ==
                    AllocationState::LIVE
                )
                {
                    allocation->second.state =
                        AllocationState::MAYBE_FREED;
                }
            }

            return newState;
        }

        newState.freeAllocation(allocationID);

        return newState;
    }

    for (AllocationId allocationID : pointer->targets)
    {
        auto allocation =
            newState.allocations.find(allocationID);

        if (allocation == newState.allocations.end())
            continue;

        AllocationInfo& info = allocation->second;

        if (info.state == AllocationState::LIVE)
        {
            info.state = AllocationState::MAYBE_FREED;
        }
    }

    return newState;
}


MemoryState dataflowAnalysis::transferAssignment(
    const IRInstruction& instruction,
    const MemoryState& state
)
{
    MemoryState newState = state;

    if (instruction.opcode != IRcode::STORE)
        return newState;

    if (instruction.operands.size() != 2)
        return newState;

    const IRValue& destination = instruction.operands[0];
    const IRValue& source = instruction.operands[1];

    //only track pointer assignments
    if (
        destination.type != IRType::PTR ||
        source.type != IRType::PTR
    )
    {
        return newState;
    }

    const VariableId destinationID = destination.id;
    const VariableId sourceID = source.id;

    //self assignment not change the state
    if (destinationID == sourceID)
        return newState;

    //remove stale information about the destination
    newState.pointers.erase(destinationID);

    //copy the source pointer information
    newState.copyPointer(destinationID, sourceID);

    return newState;
}


MemoryState dataflowAnalysis::transferPointerAssignment(
    const IRInstruction& instruction,
    const MemoryState& state
) {
    MemoryState newState = state;

    // Validate destination.
    if (!instruction.result.has_value())
        return newState;

    const IRValue& destination = *instruction.result;

    if (destination.type != IRType::PTR)
        return newState;


    // Pointer assignment requires exactly one source.
    if (instruction.operands.size() != 1)
        return newState;

    const IRValue& source = instruction.operands[0];

    if (source.type != IRType::PTR)
        return newState;


    const VariableId destinationId = destination.id;
    const VariableId sourceId = source.id;


    //self assignment
    if (destinationId == sourceId)
        return newState;


    //copy pointer information.
    if (!newState.copyPointer(destinationId, sourceId))
    {
        //source is not tracked
        //do not preserve an outdated destination state
        PointerInfo unknownPointer;

        unknownPointer.state = PointerState::UNKNOWN;

        newState.pointers.insert_or_assign(
            destinationId,
            std::move(unknownPointer)
        );
    }


    return newState;
}


MemoryState dataflowAnalysis::transferReference(
    const IRInstruction& instruction,
    const MemoryState& state
) {
    MemoryState newState = state;

    
    if (!instruction.result.has_value())
        return newState;

    const IRValue& destination = *instruction.result;

    if (destination.type != IRType::PTR)
        return newState;


    if (instruction.operands.size() != 1)
        return newState;

    const IRValue& source = instruction.operands[0];

    if (source.type != IRType::PTR)
        return newState;


    const VariableId destinationId = destination.id;
    const VariableId sourceId = source.id;


    if (destinationId == sourceId)
        return newState;


    if (!newState.copyPointer(destinationId, sourceId))
    {
        PointerInfo unknownReference;

        unknownReference.state = PointerState::UNKNOWN;

        newState.pointers.insert_or_assign(
            destinationId,
            std::move(unknownReference)
        );
    }


    return newState;
}

