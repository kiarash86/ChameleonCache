#include "cham/cli/command_parser.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <string>
#include <vector>

namespace cham::cli {

// Splits one input line into a command name and its arguments.
// An empty line gives an empty command. The name is converted to upper case,
// and extra whitespace between the words is ignored. A double-quoted part
// ("hello   world") stays one argument and keeps its spaces; inside quotes,
// \" and \\ stand for a quote and a backslash.
// Throws std::invalid_argument if a quote is not closed.
Command CommandParser::parse(const std::string& line) {
    std::vector<std::string> tokens;
    std::string current;
    bool inToken = false;
    bool inQuotes = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];

        if (inQuotes) {
            if (ch == '\\' && i + 1 < line.size() &&
                (line[i + 1] == '"' || line[i + 1] == '\\')) {
                current += line[++i];
            } else if (ch == '"') {
                inQuotes = false;
            } else {
                current += ch;
            }
        } else if (ch == '"') {
            inQuotes = true;
            inToken = true;
        } else if (std::isspace(static_cast<unsigned char>(ch))) {
            if (inToken) {
                tokens.push_back(current);
                current.clear();
                inToken = false;
            }
        } else {
            current += ch;
            inToken = true;
        }
    }

    if (inQuotes)
        throw std::invalid_argument("Unterminated quote in command");

    if (inToken)
        tokens.push_back(current);

    Command command;

    if (tokens.empty())
        return command;

    command.name = tokens.front();

    std::transform(
        command.name.begin(),
        command.name.end(),
        command.name.begin(),
        [](unsigned char ch) {
            return static_cast<char>(std::toupper(ch));
        }
    );

    command.arguments.assign(tokens.begin() + 1, tokens.end());

    return command;
}

} // namespace cham::cli
