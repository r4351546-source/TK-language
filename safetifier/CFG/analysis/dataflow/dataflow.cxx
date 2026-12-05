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

std::vector<cfg::blockId> dataflowAnalysis::ExitBlocks(
    const cfg::control_flow_graph &graph
    ) {
        if (graph.blocks.empty())
        {
            throw std::logic_error(
            "CFG: cannot get exit blocks from empty graph"
            );
        }

    std::vector<cfg::blockId> exitBlocks;

    for (const auto& block : graph.blocks)
    {
        if (block.successors.empty())
        {
            exitBlocks.push_back(block.id);
        }
    }

    return exitBlocks;
}


std::vector<cfg::blockId> dataflowAnalysis::getReachableBlocks(
    const cfg::control_flow_graph& graph,
    cfg::blockId entry
)
{
    
    auto entryIt = std::find_if(
        graph.blocks.begin(),
        graph.blocks.end(),
        [entry](const cfg::basic_block& block)
        {
            return block.id == entry;
        }
    );

    if (entryIt == graph.blocks.end())
    {
        throw std::out_of_range(
            "CFG: entry block does not exist"
        );
    }

    std::vector<cfg::blockId> reachable;

    
    std::queue<cfg::blockId> queue;
    

    
    std::unordered_set<cfg::blockId> visited;

    
    visited.insert(entry);
    queue.push(entry);

    
    while (!queue.empty())
    {
        cfg::blockId current = queue.front();
        queue.pop();

        
        reachable.push_back(current);

        
        std::vector<cfg::blockId> successors =
            getSuccessors(graph, current);

        for (cfg::blockId successor : successors)
        {
            if (visited.insert(successor).second)
            {
                queue.push(successor);
            }
        }
    }

    return reachable;
}



std::vector<cfg::blockId> dataflowAnalysis::reversePostOrder(
    const cfg::control_flow_graph &graph,
    cfg::blockId entry
) {
    auto entryIt = std::find_if(
        graph.blocks.begin(),
        graph.blocks.end(),
        [entry](const cfg::basic_block& block)
        {
            return block.id == entry;
        }
    );

    if (entryIt == graph.blocks.end()) {
        throw std::out_of_range("CFG: entry block does not exist");
    }

    std::unordered_set<cfg::blockId> visited;
    std::vector<cfg::blockId> postOrder;

    auto visit = [&](auto&& self, cfg::blockId current) -> void {
        if (!visited.insert(current).second) {
            return;
        }

        for (cfg::blockId successor : getSuccessors(graph, current)) {
            self(self, successor);
        }
        postOrder.push_back(current);
    };

    visit(visit, entry);

    std::reverse(postOrder.begin(), postOrder.end());
    return postOrder;
}



