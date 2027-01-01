#include "analyzer.hxx"

mlresult ml_analyzer::classify_allocation(const AllocationInfo &allocation) const {
    auto it = allocation.state;

    switch (it) {
        case AllocationState::LIVE:
            return mlresult::SAFE;

        case AllocationState::FREED:
            return mlresult::MEMORY_LEAK;

        case AllocationState::MAYBE_FREED:
            return mlresult::MAYBE_MEMORY_LEAK;

        case AllocationState::ESCAPED:
            return mlresult::SAFE;

        case AllocationState::UNKNOWN:
            return mlresult::UNKOWN;
    }

    return mlresult::UNKOWN;
}

std::vector<AllocationId> ml_analyzer::collect_live_allocations(
    const MemoryState &state
) const
{
    std::vector<AllocationId> result;

    for (const auto &[id, allocation] : state.allocations)
    {
        if (allocation.state == AllocationState::LIVE)
            result.push_back(id);
    }

    return result;
}

