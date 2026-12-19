#include "compiler/tkc_diagnostics/diagnostics_definitions.hxx"
#include "compiler/tkc_diagnostics/diagnostic_types.hxx"
#include <random>


std::string diagnostic_code_gen::generate_code() {
    static const std::string chars =
        "0123456789"
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

    static std::mt19937 gen(std::random_device{}());
    static std::uniform_int_distribution<> dist(
        0, chars.size() - 1
    );
    
    std::string code;
    code.reserve(12);

    for (int i = 0; i < 6; ++i) {
        code += chars[dist(gen)];
    }

    return code;
}