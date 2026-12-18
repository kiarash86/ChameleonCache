#include "helpers/check.hpp"
#include "cham/cli/command_handler.hpp"

#include <fstream>
#include <sstream>
#include <cstdio>
#include <string>

int main() {
    const std::string filename = "replay_test_workload.txt";

    {
        std::ofstream file(filename);
        CHECK(file.is_open());

        file << "PUT apple red\n";
        file << "GET apple\n";
        file << "GET orange\n";
    }

    cham::cli::CommandHandler handler;
    std::ostringstream output;

    handler.execute("CREATE 2 FIFO", output);

    output.str("");
    output.clear();

    handler.execute("REPLAY " + filename, output);

    CHECK(output.str().find("Replay completed successfully") != std::string::npos);
    CHECK(output.str().find("Requests processed: 3") != std::string::npos);
    CHECK(output.str().find("Hits: 1") != std::string::npos);
    CHECK(output.str().find("Misses: 1") != std::string::npos);

    std::remove(filename.c_str());

    return 0;
}
