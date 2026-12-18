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
    CHECK(output.str() == "OK\n");

    output.str("");
    output.clear();

    handler.execute("GET apple", output);
    CHECK(output.str() == "HIT: red\n");

    output.str("");
    output.clear();

    handler.execute("GET orange", output);
    CHECK(output.str() == "MISS: key not found\n");

    output.str("");
    output.clear();

    handler.execute("STATS", output);
    CHECK(output.str().find("Hits: 1") != std::string::npos);
    CHECK(output.str().find("Misses: 1") != std::string::npos);

    output.str("");
    output.clear();

    handler.execute("REMOVE apple", output);
    CHECK(output.str() == "OK  (removed)\n");

    output.str("");
    output.clear();

    handler.execute("REMOVE apple", output);
    CHECK(output.str() == "NOT PRESENT (no change)\n");

    output.str("");
    output.clear();

    handler.execute("CLEAR", output);
    CHECK(output.str().find("cleared") != std::string::npos);

    output.str("");
    output.clear();

    // The output format of the project text: an eviction is reported after OK.
    handler.execute("CREATE 2 LRU", output);
    output.str("");
    output.clear();
    handler.execute("PUT A 1", output);
    handler.execute("PUT B 2", output);
    output.str("");
    output.clear();
    handler.execute("GET A", output);
    CHECK(output.str() == "HIT: 1\n");
    output.str("");
    output.clear();
    handler.execute("PUT C 3", output);
    CHECK(output.str() == "OK  (evicted B)\n");

    output.str("");
    output.clear();

    handler.execute("EXIT", output);
    CHECK(output.str().find("Goodbye!") != std::string::npos);

    return 0;
}
