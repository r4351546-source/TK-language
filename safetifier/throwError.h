#pragma once
#include <string>

enum class status_code
{
    SUCCESS,
    ERROR,
    UNKNOWN
};

class diagnostics_engine;

class diagnostics_engine
{
private:
    std::string formatMessage(status_code type);
public:
    void throwError(status_code type, const std::string& message);
    
};