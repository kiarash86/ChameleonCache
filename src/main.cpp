#include "cham/cli/repl.hpp"

#include <iostream>

int main() {
    cham::cli::Repl repl;

    repl.run(std::cin, std::cout);

    return 0;
}