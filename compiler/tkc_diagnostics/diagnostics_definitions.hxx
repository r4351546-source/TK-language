#pragma once
#include "compiler/tkc_diagnostics/diagnostic_types.hxx"
#include "compiler/tkc_frontend/common/sourcepos.hxx"
#include <string>
#include <vector>

class diagnostic_code_gen {
    public:
    std::string generate_code();
};

static std::vector<std::string> diagnostic_codes;

struct diagnostic_info {
subsystem subsystem;
level level;
SourceLocation location;
};
using diagnostic = diagnostic_info;

struct diagnostics {
    diagnostic throw_diagnostic(diagnostic diagnostic);
};

