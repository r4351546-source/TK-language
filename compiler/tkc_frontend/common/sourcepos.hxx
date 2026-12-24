
#pragma once

#include <string>
#include <cstdint>

class SourceLocation {
private:
    std::string filename;
    uint32_t line;
    uint32_t column;

public:

    SourceLocation() = default;

    void addColumn() {
        ++column;
    }

    void addLine() {
        ++line;
    }

    void setFilename(const std::string& value) {
        filename = value;
    }

    void setLine(uint32_t value) {
        line = value;
    }

    void setColumn(uint32_t value) {
        column = value;
    }

    const std::string& getFilename() const {
        return filename;
    }

    uint32_t getLine() const {
        return line;
    }

    uint32_t getColumn() const {
        return column;
    }

};


inline SourceLocation source_location;