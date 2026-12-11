#include "safetifier/CFG/analysis/dataflow/solver/solver.hxx"
#include <algorithm>


void DataFlowSolver::enqueueSuccessors(
    const cfg::control_flow_graph& graph,
    cfg::blockId block,
    cfg::worklist& worklist
) {
    dataflowAnalysis analysis;

    for (cfg::blockId successor :
         analysis.getSuccessors(graph, block)) {

        worklist.push(successor);
    }
}



MemoryState DataFlowSolver::mergePredecessors(
    const cfg::control_flow_graph& graph,
    cfg::blockId block
) {
    dataflowAnalysis analysis;

    std::vector<MemoryState> states;

    for (cfg::blockId predecessor :
         analysis.getPredecessors(graph, block)) {

        auto it = graph.analysis.blocks.find(predecessor);

        if (it == graph.analysis.blocks.end())
            continue;

        if (!it->second.out.has_value())
            continue;

        states.push_back(*it->second.out);
    }

    if (states.empty())
        return MemoryState{};

    return MemoryStateMerger::merge(states);
}



void DataFlowSolver::solve(
    cfg::control_flow_graph& graph,
    const MemoryState& initialState
) {
    dataflowAnalysis analysis;

    if (graph.blocks.empty())
        throw std::logic_error("DataFlow: empty CFG");

    const auto entry = analysis.EntryBlock(graph);

    // Reset previous analysis results.
    graph.analysis.blocks.clear();

    // Get reachable blocks in RPO.
    auto order = analysis.reversePostOrder(
        graph,
        entry
    );

    cfg::worklist worklist;

    // Initialize entry state.
    analysis.setEntryState(
        graph,
        entry,
        initialState
    );

    // Initialize worklist.
    for (auto id : order)
        worklist.push(id);

    while (!worklist.empty()) {

        const cfg::blockId current =
            worklist.pop();

        // Entry keeps its boundary condition.
        MemoryState newIn;

        if (current == entry) {
            newIn = initialState;
        }
        else {
            newIn = mergePredecessors(
                graph,
                current
            );
        }

        const MemoryState oldOut =
            graph.analysis.blocks[current].out
                .value_or(MemoryState{});

        analysis.setEntryState(
            graph,
            current,
            newIn
        );

        const auto blockIt = std::find_if(
            graph.blocks.begin(),
            graph.blocks.end(),
            [current](const cfg::basic_block& block) {
                return block.id == current;
            }
        );

        if (blockIt == graph.blocks.end())
            throw std::logic_error("DataFlow: block missing");

        MemoryState newOut = analysis.transferBlock(
            graph,
            *blockIt,
            newIn
        );

        if (!analysis.stateEqual(oldOut, newOut)) {

            analysis.setExitState(
                graph,
                current,
                newOut
            );

            enqueueSuccessors(
                graph,
                current,
                worklist
            );
        }
    }
}

