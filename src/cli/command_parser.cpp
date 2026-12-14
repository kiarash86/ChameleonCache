#include "cham/cli/command_parser.hpp"

#include <sstream>
#include <algorithm>
#include <cctype>

namespace cham::cli {

Command CommandParser::parse(const std::string& input) {
    Command command;

    std::istringstream stream(input);

    stream >> command.name;

    std::transform(
        command.name.begin(),
        command.name.end(),
        command.name.begin(),
        [](unsigned char c) {
            return static_cast<char>(std::toupper(c));
        }
    );

    std::string argument;

    while (stream >> argument) {
        command.arguments.push_back(argument);
    }

    return command;
}

}