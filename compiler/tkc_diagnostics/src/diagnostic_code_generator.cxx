#include "compiler/tkc_diagnostics/diagnostics_definitions.hxx"
#include "compiler/tkc_diagnostics/diagnostic_types.hxx"
#include <random>
#include <algorithm>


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
    auto find = 
        std::find(diagnostic_codes.begin(), diagnostic_codes.end(), code);
    if(find == diagnostic_codes.end()) {
    diagnostic_codes.push_back(code);
    }
    else {
        diagnostic_code_gen::generate_code();
    }

    return code;
}

