#pragma once
#include "cfg.hxx"

namespace cfg {

using blockId = uint32_t;
using edgeId = uint32_t;

enum class edge_type {
    NORMAL,
    TRUE_BRANCH,
    FALSE_BRANCH
};



struct edge {
    cfg::edgeId id;

    cfg::blockId from;
    cfg::blockId to;

    cfg::edge_type type;
};

}

