#include "safetifier/CFG/analysis/cfgMain.h"

#include <algorithm>
#include <stdexcept>
#include <unordered_set>

std::vector<cfg::blockId> dataflowAnalysis::getSuccessors(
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

    std::vector<cfg::blockId> result;

    
    std::unordered_set<cfg::blockId> visited;

    
    for (cfg::edgeId edgeId : blockIt->successors)
    {
        
        auto edgeIt = std::find_if(
            graph.edges.begin(),
            graph.edges.end(),
            [edgeId](const cfg::edge& edge)
            {
                return edge.id == edgeId;
            }
        );

        if (edgeIt == graph.edges.end())
        {
            throw std::logic_error(
                "CFG: successor edge does not exist"
            );
        }

        const cfg::edge& currentEdge = *edgeIt;

        
        if (currentEdge.from != id)
        {
            throw std::logic_error(
                "CFG: invalid successor edge origin"
            );
        }

        
        auto targetIt = std::find_if(
            graph.blocks.begin(),
            graph.blocks.end(),
            [&currentEdge](const cfg::basic_block& block)
            {
                return block.id == currentEdge.to;
            }
        );

        if (targetIt == graph.blocks.end())
        {
            throw std::logic_error(
                "CFG: edge points to nonexistent block"
            );
        }

        
        if (visited.insert(currentEdge.to).second)
        {
            result.push_back(currentEdge.to);
        }
    }

    return result;
}
