#pragma once

#include "safetifier/sair/cfg/analysis/cfg.h"
#include "safetifier/state/memory_state.h"

class DataFlowSolver {
public:

    void solve(
        cfg::control_flow_graph& graph,
        const MemoryState& initialState
    );

    private:

    MemoryState mergePredecessors(
        const cfg::control_flow_graph& graph,
        cfg::blockId block
    );

    void enqueueSuccessors(
        const cfg::control_flow_graph& graph,
        cfg::blockId block,
        cfg::worklist& worklist
    );

};