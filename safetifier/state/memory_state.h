
#pragma once

#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <optional>

using AllocationId = uint64_t;
using VariableId = uint64_t;

enum class AllocationState
{
    LIVE,
    FREED,
    MAYBE_FREED,
    ESCAPED
};

enum class PointerState
{
    NULLPTR,
    VALID,
    DANGLING,
    UNKNOWN
};

struct AllocationInfo
{
    AllocationId id;

    AllocationState state = AllocationState::LIVE;

    VariableId owner = 0;

    bool isHeap = true;
};

struct PointerInfo
{
    PointerState state = PointerState::UNKNOWN;

    std::unordered_set<AllocationId> targets;

    bool mayBeNull = false;
};

struct MemoryState
{
    std::unordered_map<AllocationId, AllocationInfo>
        allocations;

    std::unordered_map<VariableId, PointerInfo>
        pointers;

    AllocationId nextAllocationId = 1;

    AllocationId createAllocation()
    {
    const AllocationId id = nextAllocationId++;

    allocations.emplace(
        id,
        AllocationInfo{
            id,
            AllocationState::LIVE,
            0,
            true
        }
    );

    return id;
}

    void freeAllocation(AllocationId id)
    {
        auto it = allocations.find(id);

        if (it == allocations.end())
            return;

        it->second.state = AllocationState::FREED;
        it->second.owner = 0;
    }

    void setNullPointer(VariableId variable);
    bool copyPointer(VariableId destination, VariableId source);
    bool bindPointer(VariableId variable, AllocationId allocation);
    const PointerInfo *getPointer(VariableId variable) const;
};

