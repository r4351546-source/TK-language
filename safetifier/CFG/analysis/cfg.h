#pragma once
#include "safetifier/CFG/engine/cfg.hxx"
#include "safetifier/CFG/errorEngine/throwError.h"
#include "safetifier/CFG/engine/edge.h"
#include "ir/ir.hxx"
#include "safetifier/state/memory_state.h"
#include "safetifier/state/memory_state_merging.h"

class cfgBuild {
    public:
    void addEdge(
        cfg::control_flow_graph& graph,
        cfg::blockId from,
        cfg::blockId to,
        cfg::edge_type type
    );
    void buildEdges(cfg::control_flow_graph& graph);
    void reachapilty(cfg::control_flow_graph& graph);

    public:
    cfg::control_flow_graph build(const IRFunction* function);
};

class dataflowAnalysis {
    public:
    std::vector<cfg::blockId> getSuccessors(
        const cfg::control_flow_graph& graph, 
        cfg::blockId id);
    std::vector<cfg::blockId> getPredecessors(
        const cfg::control_flow_graph& graph,
        cfg::blockId id
    );

    cfg::blockId EntryBlock(const cfg::control_flow_graph& graph);
    std::vector<cfg::blockId> ExitBlocks(const cfg::control_flow_graph& graph);

    std::vector<cfg::blockId> getReachableBlocks(
        const cfg::control_flow_graph& graph,
        cfg::blockId entry
    );
    std::vector<cfg::blockId> reversePostOrder(
        const cfg::control_flow_graph& graph,
        cfg::blockId entry
    );

    //dataflow state
    MemoryState getEntryState(const cfg::control_flow_graph& graph, 
        cfg::blockId id);
    MemoryState getExitState(const cfg::control_flow_graph& graph, 
        cfg::blockId id);
    void setEntryState(cfg::control_flow_graph& graph, 
        cfg::blockId id, 
        const MemoryState& state);
    void setExitState(cfg::control_flow_graph& graph, 
        cfg::blockId id, 
        const MemoryState& state);
    MemoryState cloneState(const MemoryState& state);
    bool stateEqual(const MemoryState& state1, const MemoryState& state2);

    //transfer functions
    MemoryState transferInstruction(
        const IRInstruction& instruction,
        const MemoryState& state);

    MemoryState transferBlock(
    const cfg::control_flow_graph& graph,
    const cfg::basic_block& block,
    const MemoryState& state
    );

    MemoryState transferAllocation(
        const IRInstruction& instruction,
        const MemoryState& state
    );

    MemoryState transferDeallocation(
        const IRInstruction& instruction,
        const MemoryState& state
    );

    MemoryState transferAssignment(
        const IRInstruction& instruction,
        const MemoryState& state
    );

    MemoryState transferPointerAssignment(
        const IRInstruction& instruction,
        const MemoryState& state
    );

    MemoryState transferReference(
        const IRInstruction& instruction,
        const MemoryState& state
    );


};

