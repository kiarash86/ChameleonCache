#include "cham/cli/command_parser.hpp"

#include <sstream>
#include <algorithm>
#include <cctype>

namespace cham::cli {

// Splits one input line into a command name and its arguments.
// An empty line gives an empty command. The name is converted to upper case,
// and extra whitespace between the words is ignored.
Command CommandParser::parse(const std::string& line) {
    std::istringstream input(line);

    Command command;

    if (!(input >> command.name)) {
        return command;
    }

    std::transform(
        command.name.begin(),
        command.name.end(),
        command.name.begin(),
        [](unsigned char ch) {
            return static_cast<char>(std::toupper(ch));
        }
    );

    std::string argument;

    while (input >> argument) {
        command.arguments.push_back(argument);
    }

    return command;
} // namespace cham::cli

} // namespace cham::cli

