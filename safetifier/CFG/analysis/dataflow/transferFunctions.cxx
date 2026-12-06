#include "safetifier/CFG/analysis/cfg.h"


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

