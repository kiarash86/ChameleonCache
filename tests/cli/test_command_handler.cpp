#include "helpers/check.hpp"
#include "cham/cli/command_handler.hpp"

#include <sstream>
#include <string>

int main() {
    cham::cli::CommandHandler handler;
    std::ostringstream output;

    handler.execute("CREATE 2 FIFO", output);
    CHECK(output.str().find("successfully") != std::string::npos);

    output.str("");
    output.clear();

    handler.execute("PUT apple red", output);
    CHECK(output.str().find("OK") != std::string::npos);

    output.str("");
    output.clear();

    handler.execute("GET apple", output);
    CHECK(output.str().find("red") != std::string::npos);

    output.str("");
    output.clear();

    handler.execute("GET orange", output);
    CHECK(output.str().find("NOT FOUND") != std::string::npos);

    output.str("");
    output.clear();

    handler.execute("STATS", output);
    CHECK(output.str().find("Hits: 1") != std::string::npos);
    CHECK(output.str().find("Misses: 1") != std::string::npos);

    output.str("");
    output.clear();

    handler.execute("REMOVE apple", output);
    CHECK(output.str().find("Removed") != std::string::npos);

    output.str("");
    output.clear();

    handler.execute("CLEAR", output);
    CHECK(output.str().find("cleared") != std::string::npos);

    output.str("");
    output.clear();

    handler.execute("EXIT", output);
    CHECK(output.str().find("Goodbye!") != std::string::npos);

    return 0;
}
