#pragma once

#include "ms.hxx"
#include "ir.hxx"
#include "memory_leaks_types.hxx"
#include "cfg.hxx"
#include <vector>

class ml_analyzer {
    public:
    mlresults analyze(cfg::control_flow_graph& graph); // mlresults ml_analyzer::analyze(cfg::control_flow_graph graph) - entry point

    mlresults analyze_exit_block(
        const cfg::control_flow_graph& graph,
        cfg::blockId id
    ) const;

    mlresult classify_allocation(const AllocationInfo& allocation) const;
    std::vector<AllocationId> collect_live_allocations(const MemoryState& state) const;
    bool is_allocation_escaped(const AllocationInfo& allocation) const;
    mlresults merge_results(const std::vector<mlresult>& results) const;
    
};


