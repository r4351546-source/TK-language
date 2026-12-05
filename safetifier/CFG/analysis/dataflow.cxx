#include "safetifier/CFG/analysis/cfg.h"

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



std::vector<cfg::blockId> dataflowAnalysis::getPredecessors(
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

    
    for (cfg::edgeId edgeId : blockIt->predecessors)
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
                "CFG: predecessor edge does not exist"
            );
        }

        const cfg::edge& currentEdge = *edgeIt;

       
        if (currentEdge.to != id)
        {
            throw std::logic_error(
                "CFG: invalid predecessor edge destination"
            );
        }

        auto sourceIt = std::find_if(
            graph.blocks.begin(),
            graph.blocks.end(),
            [&currentEdge](const cfg::basic_block& block)
            {
                return block.id == currentEdge.from;
            }
        );

        if (sourceIt == graph.blocks.end())
        {
            throw std::logic_error(
                "CFG: edge comes from nonexistent block"
            );
        }

        
        if (visited.insert(currentEdge.from).second)
        {
            result.push_back(currentEdge.from);
        }
    }

    return result;
}

cfg::blockId dataflowAnalysis::EntryBlock(const cfg::control_flow_graph &graph) {
if (graph.blocks.empty())
    {
        throw std::logic_error(
            "CFG: cannot get entry block from empty graph"
        );
    }

    auto entryIt = std::find_if(
    graph.blocks.begin(),
    graph.blocks.end(),
    [&graph](const cfg::basic_block& block)
    {
        return block.id == graph.entry;
    }
    );

    if (entryIt == graph.blocks.end())
    {
        throw std::logic_error(
            "CFG: entry block ID does not exist"
        );
    }

    return entryIt->id;

}