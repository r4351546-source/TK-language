#include "safetifier/CFG/analysis/cfg.h"
#include <algorithm>

void cfgBuild::addEdge(
    cfg::control_flow_graph &graph, 
    cfg::blockId from, 
    cfg::blockId to, 
    cfg::edge_type type
) {
if(from >= graph.blocks.size()
|| to >= graph.blocks.size()) {
    return;
}

auto sourceBlock = &graph.blocks[from];
auto targetBlock = &graph.blocks[to];

if(std::find(
    sourceBlock->successors.begin(),
    sourceBlock->successors.end(),
    to
) != sourceBlock->successors.end()) {
    return;
}

sourceBlock->successors.push_back(to);
targetBlock->predecessors.push_back(from);

}

