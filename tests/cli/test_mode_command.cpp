#include "helpers/check.hpp"
#include "cham/cli/command_handler.hpp"

#include <sstream>
#include <string>

int main() {
    cham::cli::CommandHandler handler;
    std::ostringstream output;

    handler.execute("CREATE 2 FIFO", output);

    output.str("");
    output.clear();

    handler.execute("PUT apple red", output);
    handler.execute("PUT banana yellow", output);

    output.str("");
    output.clear();

    handler.execute("MODE LRU", output);
    CHECK(output.str().find("successfully") != std::string::npos);

    output.str("");
    output.clear();

    handler.execute("GET apple", output);
    CHECK(output.str().find("red") != std::string::npos);

    output.str("");
    output.clear();

    handler.execute("MODE LFU", output);
    CHECK(output.str().find("successfully") != std::string::npos);

    output.str("");
    output.clear();

    handler.execute("GET banana", output);
    CHECK(output.str().find("yellow") != std::string::npos);

    output.str("");
    output.clear();

    handler.execute("MODE ADAPTIVE", output);
    CHECK(output.str().find("successfully") != std::string::npos);

    output.str("");
    output.clear();

    handler.execute("GET apple", output);
    CHECK(output.str().find("red") != std::string::npos);

    output.str("");
    output.clear();

    handler.execute("MODE FIFO", output);
    CHECK(output.str().find("successfully") != std::string::npos);

    output.str("");
    output.clear();

    handler.execute("GET banana", output);
    CHECK(output.str().find("yellow") != std::string::npos);

    return 0;
}
