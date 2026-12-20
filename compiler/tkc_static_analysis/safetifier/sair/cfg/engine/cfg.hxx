#pragma once
#include <cstdint>
#include <unordered_map> 
#include <optional>
#include <queue>
#include <unordered_set>
#include <stdexcept>

#include "ir/ir.hxx"
#include "edge.hxx"
#include "safetifier/state/memory_state.h"

namespace cfg {
    struct block_memory_state {
    std::optional<MemoryState> in;
    std::optional<MemoryState> out;
};

struct analysis_state {
    std::unordered_map<blockId, block_memory_state> blocks;
};


struct basic_block {
    blockId id;

    std::vector<edgeId> predecessors;
    std::vector<edgeId> successors;
};

struct control_flow_graph {
    const IRFunction* function = nullptr;

    blockId entry = 0;

    std::vector<basic_block> blocks;
    std::vector<edge> edges;
    analysis_state analysis;
};

struct worklist {
    std::queue<blockId> queue;
    std::unordered_set<blockId> inQueue;
    void push(blockId id);
    bool empty() const;
    blockId pop();
};

}


inline cfg::blockId cfg::worklist::pop() {
    if (queue.empty())
        throw std::runtime_error("Worklist is empty");

    blockId id = queue.front();
    queue.pop();

    inQueue.erase(id);

    return id;
}

inline void cfg::worklist::push(blockId id) {
    if (inQueue.insert(id).second)
        queue.push(id);
}

inline bool cfg::worklist::empty() const {
    return queue.empty();
}

inline void cfg::worklist::push(blockId id) {
    if (inQueue.insert(id).second) {
        queue.push(id);
    }
}

inline bool cfg::worklist::empty() const {
    return queue.empty();
}