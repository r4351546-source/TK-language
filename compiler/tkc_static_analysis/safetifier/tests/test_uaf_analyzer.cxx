
#include "safetifier/sair/analyses/uaf/uaf_methods.h"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {

int passed = 0;
int failed = 0;

void check(
    const std::string& name,
    UAFResult actual,
    UAFResult expected
) {
    if (actual == expected) {
        ++passed;
        std::cout << "[PASS] " << name << '\n';
    } else {
        ++failed;
        std::cout << "[FAIL] " << name << '\n';
    }
}

IRInstruction makeInstruction(
    IRcode opcode,
    std::vector<IRValue> operands
) {
    IRInstruction instruction{};
    instruction.opcode = opcode;
    instruction.operands = std::move(operands);
    return instruction;
}

IRValue ptr(VariableId id) {
    return IRValue{id, IRType::PTR};
}

IRValue i32(uint64_t id) {
    return IRValue{id, IRType::I32};
}

} // namespace

int main() {
    // 1. LOAD from a live allocation
    {
        MemoryState memory;
        const auto allocation = memory.createAllocation();
        memory.bindPointer(1, allocation);

        analyzeUAF analyzer(memory);

        const auto instruction = makeInstruction(
            IRcode::LOAD, {ptr(1)}
        );

        check(
            "LOAD from LIVE allocation",
            analyzer.analyzeInstruction(instruction, memory),
            UAFResult::SAFE
        );
    }

    // 2. LOAD after FREE
    {
        MemoryState memory;
        const auto allocation = memory.createAllocation();
        memory.bindPointer(1, allocation);
        memory.freeAllocation(allocation);

        analyzeUAF analyzer(memory);

        const auto instruction = makeInstruction(
            IRcode::LOAD, {ptr(1)}
        );

        check(
            "LOAD after FREE",
            analyzer.analyzeInstruction(instruction, memory),
            UAFResult::USE_AFTER_FREE
        );
    }

    // 3. STORE through a dangling destination pointer
    {
        MemoryState memory;
        const auto allocation = memory.createAllocation();
        memory.bindPointer(1, allocation);
        memory.freeAllocation(allocation);

        analyzeUAF analyzer(memory);

        const auto instruction = makeInstruction(
            IRcode::STORE,
            {ptr(1), i32(100)}
        );

        check(
            "STORE through dangling pointer",
            analyzer.analyzeInstruction(instruction, memory),
            UAFResult::USE_AFTER_FREE
        );
    }

    // 4. CALL with a dangling pointer argument
    {
        MemoryState memory;
        const auto allocation = memory.createAllocation();
        memory.bindPointer(1, allocation);
        memory.freeAllocation(allocation);

        analyzeUAF analyzer(memory);

        const auto instruction = makeInstruction(
            IRcode::CALL, {ptr(1)}
        );

        check(
            "CALL with dangling pointer",
            analyzer.analyzeInstruction(instruction, memory),
            UAFResult::USE_AFTER_FREE
        );
    }

    // 5. CALL with a valid pointer argument
    {
        MemoryState memory;
        const auto allocation = memory.createAllocation();
        memory.bindPointer(1, allocation);

        analyzeUAF analyzer(memory);

        const auto instruction = makeInstruction(
            IRcode::CALL, {ptr(1)}
        );

        check(
            "CALL with valid pointer",
            analyzer.analyzeInstruction(instruction, memory),
            UAFResult::SAFE
        );
    }

    // 6. CALL with an unknown pointer.
    {
        MemoryState memory;
        analyzeUAF analyzer(memory);

        const auto instruction = makeInstruction(
            IRcode::CALL, {ptr(999)}
        );

        check(
            "CALL with unknown pointer",
            analyzer.analyzeInstruction(instruction, memory),
            UAFResult::UNKNOWN
        );
    }

    // 7. Alias must preserve allocation identity
    {
        MemoryState memory;
        const auto allocation = memory.createAllocation();

        memory.bindPointer(1, allocation);
        memory.copyPointer(2, 1);

        memory.freeAllocation(allocation);

        analyzeUAF analyzer(memory);

        const auto instruction = makeInstruction(
            IRcode::LOAD, {ptr(2)}
        );

        check(
            "LOAD through alias after FREE",
            analyzer.analyzeInstruction(instruction, memory),
            UAFResult::USE_AFTER_FREE
        );
    }

    // 8. Double free
    {
        MemoryState memory;
        const auto allocation = memory.createAllocation();
        memory.bindPointer(1, allocation);

        analyzeUAF analyzer(memory);

        memory.freeAllocation(allocation);

        check(
            "Double free",
            analyzer.analyzeFree(1, memory),
            UAFResult::DOUBLE_FREE
        );
    }

    // 9. LOAD through nullptr
    {
        MemoryState memory;
        memory.setNullPointer(1);

        analyzeUAF analyzer(memory);

        const auto instruction = makeInstruction(
            IRcode::LOAD, {ptr(1)}
        );

        check(
            "LOAD through nullptr",
            analyzer.analyzeInstruction(instruction, memory),
            UAFResult::SAFE
        );
    }

    std::cout << "\n========== UAF TEST RESULTS ==========\n";
    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failed << '\n';

    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}


