#pragma once
#include "cfg.hxx"

struct edge {
    std::unique_ptr<basic_block> from;
    std::unique_ptr<basic_block> to;

    bool normal;
    bool true_branch;
    bool false_branch;
};