#include "cham/cli/repl.hpp"

#include "cham/cli/command_handler.hpp"
#include "cham/cli/command_parser.hpp"

#include <iostream>
#include <memory>
#include <string>

namespace cham::cli {

void Repl::run(std::istream& input, std::ostream& output) {
    CommandHandler handler;
    std::unique_ptr<cham::core::ICache> cache;

    std::string line;

    output << "Welcome to ChameleonCache!\n";
    output << "Type CREATE <capacity> <FIFO|LRU|LFU> to begin.\n";

    while (true) {
        output << "cham> ";

        if (!std::getline(input, line)) {
            break;
        }

        Command command = CommandParser::parse(line);

        if (command.name.empty()) {
            continue;
        }

        std::string result;

        if (!handler.execute(command, cache, result)) {
            output << result << '\n';
            break;
        }

        if (!result.empty()) {
            output << result << '\n';
        }
    }
}

}
