#include "cham/cli/command_handler.hpp"

#include <iostream>

int main() {
    cham::cli::CommandHandler handler;

    std::cout << "================================\n";
    std::cout << "       ChameleonCache CLI\n";
    std::cout << "================================\n";
    std::cout << "Type EXIT to quit.\n\n";

    handler.run(std::cin, std::cout);

    return 0;
}
