#include "helpers/check.hpp"
#include "helpers/cli.hpp"

#include <cstdio>
#include <fstream>
#include <string>

using cham::test::run;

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
    run(handler, "CREATE 2 FIFO");

    CHECK_EQ(run(handler, "REPLAY " + filename),
             "Replay completed successfully.\n"
             "Requests processed: 3\n"
             "Hits: 1\n"
             "Misses: 1\n"
             "Evictions: 0\n"
             "Hit rate: 50.00%\n"
             "Cache totals so far (all operations): hits 1, misses 1, evictions 0\n");

    // Second replay of the same file: the numbers are those of this run only (the cache
    // keeps "apple", so the first GET is a hit again), and the totals are shown separately.
    CHECK_EQ(run(handler, "REPLAY " + filename),
             "Replay completed successfully.\n"
             "Requests processed: 3\n"
             "Hits: 1\n"
             "Misses: 1\n"
             "Evictions: 0\n"
             "Hit rate: 50.00%\n"
             "Cache totals so far (all operations): hits 2, misses 2, evictions 0\n");

    // STATS still shows the totals of the whole cache.
    CHECK_EQ(run(handler, "STATS"),
             "Mode: FIFO\n"
             "Capacity: 2\n"
             "Entries: 1\n"
             "Hits: 2\n"
             "Misses: 2\n"
             "Evictions: 0\n"
             "Hit rate: 50.00%\n");

    // A replay without any GET has no hit rate.
    {
        const std::string putsOnly = "replay_test_puts_only.txt";
        {
            std::ofstream file(putsOnly);
            file << "PUT k v\n";
        }

        CHECK_EQ(run(handler, "REPLAY " + putsOnly),
                 "Replay completed successfully.\n"
                 "Requests processed: 1\n"
                 "Hits: 0\n"
                 "Misses: 0\n"
                 "Evictions: 0\n"
                 "Hit rate: N/A\n"
                 "Cache totals so far (all operations): hits 2, misses 2, evictions 0\n");

        std::remove(putsOnly.c_str());
    }

    // Evictions of one run are counted in that run.
    {
        const std::string evicting = "replay_test_evictions.txt";
        {
            std::ofstream file(evicting);
            file << "PUT a 1\nPUT b 2\nPUT c 3\nPUT d 4\n";
        }

        const auto output = run(handler, "REPLAY " + evicting);
        CHECK(cham::test::has(output, "Requests processed: 4\n"));
        // The cache held apple and k; every PUT of a new key evicts the oldest entry.
        CHECK(cham::test::has(output, "Evictions: 4\n"));

        std::remove(evicting.c_str());
    }

    // Errors: a missing file and wrong usage.
    CHECK(cham::test::has(run(handler, "REPLAY no_such_file.txt"), "Error: "));
    CHECK_EQ(run(handler, "REPLAY"), "Error: Usage: REPLAY <filename>\n");
    cham::cli::CommandHandler empty;
    CHECK_EQ(run(empty, "REPLAY " + filename), "Error: Create a cache first.\n");

    std::remove(filename.c_str());

    return 0;
}
