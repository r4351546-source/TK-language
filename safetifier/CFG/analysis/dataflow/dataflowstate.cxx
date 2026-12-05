#include "safetifier/CFG/analysis/cfg.h"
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
