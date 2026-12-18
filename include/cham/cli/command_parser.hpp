#pragma once

#include <string>
#include <vector>

namespace cham::cli {

struct Command {
    std::string name;
    std::vector<std::string> arguments;
};

class CommandParser {
public:
    // Throws std::invalid_argument if a double quote is not closed.
    static Command parse(const std::string& line);
};

} // namespace cham::cli
