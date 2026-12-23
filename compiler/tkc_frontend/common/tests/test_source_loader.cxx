#include "source/source_loader.hxx"

#include <cstdlib>
#include <filesystem>
#include <initializer_list>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

void expectStatements(const std::filesystem::path& file,
                      std::initializer_list<std::string_view> names) {
    SourceLoader loader;
    const auto tokens = loader.load(file);
    if (tokens.size() != 2 * names.size() + 1) {
        throw std::runtime_error(file.string() + ": unexpected token count");
    }

    std::size_t index = 0;
    for (auto name : names) {
        const auto& identifier = tokens.at(index++);
        const auto& semicolon = tokens.at(index++);
        if (identifier.TokenType != tokenType::IDENTIFIER || identifier.lexeme != name ||
            semicolon.TokenType != tokenType::semicolon) {
            throw std::runtime_error(file.string() + ": expected " + std::string(name) +
                                     "; at token " + std::to_string(index - 2));
        }
    }
    if (tokens.back().TokenType != tokenType::eof) {
        throw std::runtime_error(file.string() + ": expected one trailing EOF");
    }
}

void expectMissingInclude(const std::filesystem::path& file) {
    SourceLoader loader;
    try {
        loader.load(file);
    } catch (const std::runtime_error& error) {
        // Match the missing dependency, without depending on the absolute path.
        if (std::string_view(error.what()).find("absent.tk") != std::string_view::npos) return;
        throw;
    }
    throw std::runtime_error("missing include did not produce an error");
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Expected the source-loader fixture directory\n";
        return EXIT_FAILURE;
    }
    const std::filesystem::path fixtures(argv[1]);
    try {
        expectStatements(fixtures / "parts/two.tk", {"second"});
        expectStatements(fixtures / "parts/one.tk", {"first", "second"});
        // Two includes point to the same leaf, both directly and via another file.
        // Each inc is expanded in place, not deduplicated like a library import.
        expectStatements(fixtures / "main.tk", {"start", "first", "second", "middle",
                                                "second", "first", "second", "end"});
        expectMissingInclude(fixtures / "missing.tk");
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] source loader: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
