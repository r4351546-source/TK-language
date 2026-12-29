#include "sourcepos.hxx"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {

void expect(bool condition, const char* message) {
    if (!condition) throw std::logic_error(message);
}

void advanceAndCopy() {
    SourceLocation cursor;
    expect(cursor.getFilename().empty(), "initial filename");

    // Set both coordinates before reading a default-initialized location.
    cursor.setFilename("main.tk");
    cursor.setLine(3);
    cursor.setColumn(7);
    const SourceLocation saved = cursor;

    cursor.addColumn();
    expect(cursor.getLine() == 3 && cursor.getColumn() == 8, "advance column");
    cursor.addLine();
    expect(cursor.getLine() == 4 && cursor.getColumn() == 8, "advance line");
    expect(cursor.getFilename() == "main.tk", "advancing changed the filename");

    cursor.setFilename("part.tk");
    expect(cursor.getFilename() == "part.tk", "replace filename");
    expect(saved.getFilename() == "main.tk" && saved.getLine() == 3 && saved.getColumn() == 7,
           "advancing the cursor changed a saved location");
}

void coordinateBounds() {
    SourceLocation cursor{};
    expect(cursor.getLine() == 0 && cursor.getColumn() == 0, "value initialization");

    constexpr auto max = std::numeric_limits<std::uint32_t>::max();
    cursor.setLine(max - 1);
    cursor.addLine();
    expect(cursor.getLine() == max && cursor.getColumn() == 0, "maximum line");

    cursor.setColumn(max - 1);
    cursor.addColumn();
    cursor.setLine(0);
    expect(cursor.getLine() == 0 && cursor.getColumn() == max, "maximum column");
}

} // namespace

int main() {
    try {
        advanceAndCopy();
        coordinateBounds();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] source location: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
