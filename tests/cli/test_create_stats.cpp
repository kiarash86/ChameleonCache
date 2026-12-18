#include "helpers/check.hpp"
#include "helpers/cli.hpp"

using cham::test::run;

int main() {
    // CREATE with capacity only: the policy defaults to FIFO.
    {
        cham::cli::CommandHandler handler;
        CHECK_EQ(run(handler, "CREATE 3"), "Cache created successfully.\n");
        CHECK_EQ(run(handler, "STATS"),
                 "Mode: FIFO\n"
                 "Capacity: 3\n"
                 "Entries: 0\n"
                 "Hits: 0\n"
                 "Misses: 0\n"
                 "Evictions: 0\n"
                 "Hit rate: N/A\n");
    }

    // CREATE with an explicit policy (lower case is accepted), and STATS shows the mode.
    {
        cham::cli::CommandHandler handler;
        CHECK_EQ(run(handler, "CREATE 4 LRU"), "Cache created successfully.\n");
        CHECK_EQ(run(handler, "STATS"),
                 "Mode: LRU\n"
                 "Capacity: 4\n"
                 "Entries: 0\n"
                 "Hits: 0\n"
                 "Misses: 0\n"
                 "Evictions: 0\n"
                 "Hit rate: N/A\n");
    }
    {
        cham::cli::CommandHandler handler;
        CHECK_EQ(run(handler, "CREATE 4 lfu"), "Cache created successfully.\n");
        CHECK(cham::test::has(run(handler, "STATS"), "Mode: LFU\nCapacity: 4\n"));
    }

    // Entries follows the number of stored keys; evictions are counted.
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 3");
        run(handler, "PUT a 1");
        run(handler, "PUT b 2");
        CHECK_EQ(run(handler, "STATS"),
                 "Mode: FIFO\n"
                 "Capacity: 3\n"
                 "Entries: 2\n"
                 "Hits: 0\n"
                 "Misses: 0\n"
                 "Evictions: 0\n"
                 "Hit rate: N/A\n");
        run(handler, "PUT c 3");
        CHECK_EQ(run(handler, "PUT d 4"), "OK  (evicted a)\n");
        CHECK_EQ(run(handler, "STATS"),
                 "Mode: FIFO\n"
                 "Capacity: 3\n"
                 "Entries: 3\n"
                 "Hits: 0\n"
                 "Misses: 0\n"
                 "Evictions: 1\n"
                 "Hit rate: N/A\n");
    }

    // Adaptive: mode, active policy, switches and evaluations are all shown.
    {
        cham::cli::CommandHandler handler;
        CHECK_EQ(run(handler, "CREATE 3 ADAPTIVE"), "Cache created successfully.\n");
        CHECK_EQ(run(handler, "STATS"),
                 "Mode: ADAPTIVE\n"
                 "Capacity: 3\n"
                 "Entries: 0\n"
                 "Hits: 0\n"
                 "Misses: 0\n"
                 "Evictions: 0\n"
                 "Hit rate: N/A\n"
                 "Active policy: FIFO\n"
                 "Switches: 0\n"
                 "Evaluations: 0\n");
    }

    // Bad usage reports an error with the usage text.
    {
        cham::cli::CommandHandler handler;
        const std::string usage = "Error: Usage: CREATE <capacity> [FIFO|LRU|LFU|ADAPTIVE]\n";
        CHECK_EQ(run(handler, "CREATE"), usage);
        CHECK_EQ(run(handler, "CREATE 3 FIFO extra"), usage);
        CHECK_EQ(run(handler, "CREATE 0"), "Error: capacity must be a positive integer\n");
    }

    // A failed CREATE keeps the cache that already exists.
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 3 LRU");
        run(handler, "PUT a 1");
        CHECK_EQ(run(handler, "CREATE x LRU"),
                 "Error: Invalid capacity: x (expected a positive whole number)\n");
        CHECK_EQ(run(handler, "GET a"), "HIT: 1\n");
    }

    return 0;
}
