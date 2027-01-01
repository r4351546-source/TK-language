
#pragma once

#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <optional>

using AllocationId = uint64_t;
using VariableId = uint64_t;

enum class FreeResult
{
    FREED,
    UNKNOWN_ALLOCATION,
    DOUBLE_FREE,
    MAYBE_FREED,
    NOT_HEAP,
    UNKNOWN_STATE
};


enum class AllocationState
{
    LIVE,
    FREED,
    MAYBE_FREED,
    ESCAPED,
    UNKNOWN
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

    bool escaped = false;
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
            true,
            false
        }
    );

    return id;
}

    FreeResult freeAllocation(AllocationId id);

    void setNullPointer(VariableId variable);
    bool copyPointer(VariableId destination, VariableId source);
    bool bindPointer(VariableId variable, AllocationId allocation);
    PointerState getPointerState(VariableId variable) const;
    const PointerInfo *getPointer(VariableId variable) const;
};

