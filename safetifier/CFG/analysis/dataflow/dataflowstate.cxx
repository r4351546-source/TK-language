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


