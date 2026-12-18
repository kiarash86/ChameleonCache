#include "cham/cli/command_handler.hpp"

#include <fstream>
#include <iostream>

// Usage:
//   chameleon               interactive mode (prompt "cache> ")
//   chameleon <script>      runs the commands of a script file, one per line
int main(int argc, char* argv[]) {
    cham::cli::CommandHandler handler;

    if (argc > 2) {
        std::cerr << "Usage: " << argv[0] << " [script-file]\n";
        return 2;
    }

    if (argc == 2) {
        std::ifstream script(argv[1]);

        if (!script) {
            std::cerr << "Error: cannot open script file: " << argv[1] << '\n';
            return 1;
        }

        handler.run(script, std::cout);
        return 0;
    }

    std::cout << "================================\n";
    std::cout << "       ChameleonCache CLI\n";
    std::cout << "================================\n";
    std::cout << "Type EXIT (or press Ctrl+D) to quit.\n\n";

    handler.run(std::cin, std::cout, true);

    return 0;
}
