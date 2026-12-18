#pragma once

#include "cham/cli/command_handler.hpp"

#include <cstddef>
#include <sstream>
#include <string>
#include <vector>

namespace cham::test {

// Runs one command and returns everything it printed.
inline std::string run(cham::cli::CommandHandler& handler, const std::string& line) {
    std::ostringstream output;
    handler.execute(line, output);
    return output.str();
}

inline bool has(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

// Position of a part in the text; npos when it is missing (used to check the order of lines).
inline std::size_t at(const std::string& text, const std::string& part) {
    return text.find(part);
}

// Splits a line into words (used for the rows of the COMPARE table).
inline std::vector<std::string> words(const std::string& line) {
    std::istringstream input(line);
    std::vector<std::string> result;
    std::string word;

    while (input >> word)
        result.push_back(word);

    return result;
}

// The words of the first line that starts with `prefix`; empty when there is none.
inline std::vector<std::string> rowOf(const std::string& text, const std::string& prefix) {
    std::istringstream input(text);
    std::string line;

    while (std::getline(input, line))
        if (line.rfind(prefix, 0) == 0)
            return words(line);

    return {};
}

} // namespace cham::test
