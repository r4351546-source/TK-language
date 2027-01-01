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

bool ml_analyzer::is_allocation_escaped(const AllocationInfo &allocation) const {
    return allocation.escaped;
}


mlresults ml_analyzer::merge_results(
    const std::vector<mlresult> &results
) const {
    bool has_leaks = false;
    bool has_safes = false;
    bool has_unknown = false;

    for (const auto &result : results) {
        switch (result) {
            case mlresult::MEMORY_LEAK:
            case mlresult::MAYBE_MEMORY_LEAK:
                has_leaks = true;
                break;

            case mlresult::SAFE:
                has_safes = true;
                break;

            case mlresult::UNKOWN:
                has_unknown = true;
                break;
        }
    }

    if (has_leaks && has_safes && has_unknown)
        return mlresults::HAVE_MEMORY_LEAKS_AND_SAFES_AND_UNKOWN;

    if (has_leaks && has_safes)
        return mlresults::HAVE_MEMORY_LEAKS_AND_SAFES;

    if (has_leaks && has_unknown)
        return mlresults::HAVE_MEMORY_LEAKS_AND_UNKOWN;

    if (has_safes && has_unknown)
        return mlresults::HAVE_SAFES_AND_UNKOWN;

    if (has_leaks)
        return mlresults::ALL_MEMORY_LEAKS;

    if (has_safes)
        return mlresults::ALL_SAFES;

    return mlresults::ALL_UNKOWN;
}

