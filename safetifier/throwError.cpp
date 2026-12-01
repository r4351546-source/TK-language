#include "throwError.h"
#include <iostream>

std::string diagnostics_engine::formatMessage(status_code type) {
    std::string message;
    switch (type) {
        case status_code::SUCCESS:
            message = "SUCCESS";
            break;
        case status_code::ERROR:
            message = "ERROR";
            break;
        case status_code::UNKNOWN:
            message = "UNKNOWN";
            break;
        default:
            message = "UNKNOWN";
    }
    std::cerr << "Error type: " << message << std::endl;
    return message;
    }


void diagnostics_engine::throwError(status_code type, const std::string& message) {
    std::cerr << message << std::endl;
    std::cerr << "Error type: " << formatMessage(type) << std::endl;
}

