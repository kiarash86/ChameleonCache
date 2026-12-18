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

    // Second replay of the same file: the numbers are those of this run only
    // (the cache keeps "apple", so the first GET is a hit again), and the totals
    // are shown separately.
    output.str("");
    output.clear();

    handler.execute("REPLAY " + filename, output);

    CHECK(output.str().find("Hits: 1\n") != std::string::npos);
    CHECK(output.str().find("Misses: 1\n") != std::string::npos);
    CHECK(output.str().find("Hits: 2") == std::string::npos);
    CHECK(output.str().find("Hit rate: 50.00%") != std::string::npos);
    CHECK(output.str().find("hits 2, misses 2, evictions 0") != std::string::npos);

    output.str("");
    output.clear();

    handler.execute("STATS", output);

    // STATS still shows the totals of the whole cache.
    CHECK(output.str().find("Hits: 2") != std::string::npos);
    CHECK(output.str().find("Misses: 2") != std::string::npos);

    // A replay without any GET has no hit rate.
    {
        const std::string putsOnly = "replay_test_puts_only.txt";
        {
            std::ofstream file(putsOnly);
            file << "PUT k v\n";
        }

        output.str("");
        output.clear();
        handler.execute("REPLAY " + putsOnly, output);

        CHECK(output.str().find("Hits: 0") != std::string::npos);
        CHECK(output.str().find("Hit rate: N/A") != std::string::npos);

        std::remove(putsOnly.c_str());
    }

    std::remove(filename.c_str());

    return 0;
}
