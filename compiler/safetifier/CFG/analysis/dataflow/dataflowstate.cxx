#include "safetifier/CFG/analysis/cfg.h"
#include "safetifier/state/memory_state_merging.h"
#include <algorithm>


MemoryState dataflowAnalysis::getEntryState(
    const cfg::control_flow_graph& graph,
    cfg::blockId id
)
{
    auto blockIt = std::find_if(
        graph.blocks.begin(),
        graph.blocks.end(),
        [id](const cfg::basic_block& block)
        {
            return block.id == id;
        }
    );

    if (blockIt == graph.blocks.end())
    {
        throw std::out_of_range(
            "CFG: block ID does not exist"
        );
    }

    auto stateIt = graph.analysis.blocks.find(id);

    if (stateIt == graph.analysis.blocks.end())
    {
        throw std::logic_error(
            "Dataflow: block state does not exist"
        );
    }

    if (!stateIt->second.in.has_value())
    {
        throw std::logic_error(
            "Dataflow: entry state is not initialized"
        );
    }

    return *stateIt->second.in;
}




MemoryState dataflowAnalysis::getExitState(
    const cfg::control_flow_graph& graph,
    cfg::blockId id
)
{
    auto blockIt = std::find_if(
        graph.blocks.begin(),
        graph.blocks.end(),
        [id](const cfg::basic_block& block)
        {
            return block.id == id;
        }
    );

    if (blockIt == graph.blocks.end())
    {
        throw std::out_of_range(
            "CFG: block ID does not exist"
        );
    }

    auto stateIt = graph.analysis.blocks.find(id);

    if (stateIt == graph.analysis.blocks.end())
    {
        throw std::logic_error(
            "Dataflow: block state does not exist"
        );
    }

    if (!stateIt->second.out.has_value())
    {
        throw std::logic_error(
            "Dataflow: exit state is not initialized"
        );
    }

    return *stateIt->second.out;
}



void dataflowAnalysis::setEntryState(
    cfg::control_flow_graph& graph,
    cfg::blockId id,
    const MemoryState& state
)
{
    auto blockIt = std::find_if(
        graph.blocks.begin(),
        graph.blocks.end(),
        [id](const cfg::basic_block& block)
        {
            return block.id == id;
        }
    );

    if (blockIt == graph.blocks.end())
    {
        throw std::out_of_range(
            "CFG: block ID does not exist"
        );
    }

    auto& blockState = graph.analysis.blocks[id];

    blockState.in = cloneState(state);
}


void dataflowAnalysis::setExitState(
    cfg::control_flow_graph &graph,
    cfg::blockId id, const MemoryState &state
    ) {

    auto blockIt = std::find_if(
        graph.blocks.begin(),
        graph.blocks.end(),
        [id](const cfg::basic_block& block) {
            return block.id == id;
        }
    );

    if (blockIt == graph.blocks.end()) {
        throw std::out_of_range("CFG: block ID does not exist");
    }

    graph.analysis.blocks[id].out = cloneState(state);

}



MemoryState dataflowAnalysis::cloneState(const MemoryState &state)
{
    return MemoryState(state);
}



bool dataflowAnalysis::stateEqual(
    const MemoryState& state1,
    const MemoryState& state2
)
{
    if (state1.nextAllocationId != state2.nextAllocationId)
        return false;

    if (state1.allocations.size() != state2.allocations.size())
        return false;

    for (const auto& [id, allocation1] : state1.allocations)
    {
        const auto it = state2.allocations.find(id);

        if (it == state2.allocations.end())
            return false;

        const AllocationInfo& allocation2 = it->second;

        if (allocation1.id != allocation2.id ||
            allocation1.state != allocation2.state ||
            allocation1.owner != allocation2.owner ||
            allocation1.isHeap != allocation2.isHeap)
            return false;
    }

    if (state1.pointers.size() != state2.pointers.size())
        return false;

    for (const auto& [variable, pointer1] : state1.pointers)
    {
        const auto it = state2.pointers.find(variable);

        if (it == state2.pointers.end())
            return false;

        const PointerInfo& pointer2 = it->second;

        if (pointer1.state != pointer2.state ||
            pointer1.mayBeNull != pointer2.mayBeNull ||
            pointer1.targets != pointer2.targets)
            return false;
    }

    return true;
}

