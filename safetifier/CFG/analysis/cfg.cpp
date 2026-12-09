#include "safetifier/CFG/analysis/cfg.h"
#include <algorithm>


void cfgBuild::addEdge(
    cfg::control_flow_graph& graph,
    cfg::blockId from,
    cfg::blockId to,
    cfg::edge_type type
) {
    if (
        from >= graph.blocks.size() ||
        to >= graph.blocks.size()
    ) {
        throw std::out_of_range(
            "CFG: invalid edge target"
        );
    }

    //перевіряємо чи таке ребро вже існує 
    for (const cfg::edge& existing : graph.edges) {
        if (
            existing.from == from &&
            existing.to == to &&
            existing.type == type
        ) {
            return;
        }
    }

    if (
        graph.edges.size() >
        std::numeric_limits<cfg::edgeId>::max()
    ) {
        throw std::overflow_error(
            "CFG: maximum edge ID reached"
        );
    }

    const cfg::edgeId id =
        static_cast<cfg::edgeId>(graph.edges.size());

    //робимо нове ребро
    graph.edges.push_back({
        id,
        from,
        to,
        type
    });

    //зберігаємо id ребра в обох блоках
    graph.blocks[from].successors.push_back(id);
    graph.blocks[to].predecessors.push_back(id);
}



void cfgBuild::buildEdges(
    cfg::control_flow_graph& graph
) {
    if (!graph.function) {
        throw std::invalid_argument(
            "CFG: function is nullptr"
        );
    }

    const IRFunction& function = *graph.function;

    if (graph.blocks.size() != function.blocks.size()) {
        throw std::logic_error(
            "CFG: block count mismatch"
        );
    }

    //очищаємо попередні звязки
    graph.edges.clear();

    for (cfg::basic_block& block : graph.blocks) {
        block.predecessors.clear();
        block.successors.clear();
    }

    //проходимо по всіх IR BasicBlock
    for (size_t i = 0; i < function.blocks.size(); ++i) {

        const BasicBlock& irBlock = function.blocks[i];

        if (graph.blocks[i].id != i) {
            throw std::logic_error(
                "CFG: invalid block ID"
            );
        }

        if (irBlock.instructions.empty()) {
            throw std::logic_error(
                "CFG: empty IR BasicBlock"
            );
        }

        //отримуємо останню інструкцію
        const IRInstruction& terminator =
            irBlock.instructions.back();

        const cfg::blockId currentBlock =
            static_cast<cfg::blockId>(i);

        switch (terminator.opcode) {

            case IRcode::JMP: {

                if (terminator.targets.size() != 1) {
                    throw std::logic_error(
                        "CFG: invalid JMP targets"
                    );
                }

                addEdge(
                    graph,
                    currentBlock,
                    terminator.targets[0],
                    cfg::edge_type::NORMAL
                );

                break;
            }

            case IRcode::BR: {

                if (terminator.targets.size() != 2) {
                    throw std::logic_error(
                        "CFG: invalid BR targets"
                    );
                }

                //перехід якщо умова істинна
                addEdge(
                    graph,
                    currentBlock,
                    terminator.targets[0],
                    cfg::edge_type::TRUE_BRANCH
                );

                // перехід якщо умова хибна
                addEdge(
                    graph,
                    currentBlock,
                    terminator.targets[1],
                    cfg::edge_type::FALSE_BRANCH
                );

                break;
            }

            case IRcode::RET: {

                //RET завершує виконання функції
                //Нових ребер не створюємо

                break;
            }

            default: {

                throw std::logic_error(
                    "CFG: BasicBlock has no valid terminator"
                );

            }
        }
    }
}


cfg::control_flow_graph cfgBuild::build(
    const IRFunction* function
) {
    if (!function) {
        throw std::invalid_argument(
            "CFG: function is nullptr"
        );
    }

    if (function->blocks.empty()) {
        throw std::logic_error(
            "CFG: function has no BasicBlocks"
        );
    }

    if (function->blocks.size() >
        std::numeric_limits<cfg::blockId>::max()) {
        throw std::overflow_error(
            "CFG: maximum block ID reached"
        );
    }

    cfg::control_flow_graph graph;

    // Привязуємо IRFunction
    graph.function = function;

    //перший блок це точка входу
    graph.entry = 0;

    //створюємо CFG BasicBlocks
    graph.blocks.reserve(function->blocks.size());

    for (size_t i = 0; i < function->blocks.size(); ++i) {
        graph.blocks.push_back({
            static_cast<cfg::blockId>(i),
            {},
            {}
        });
    }

    //будуємо ребра між блоками
    buildEdges(graph);

    return graph;
}


