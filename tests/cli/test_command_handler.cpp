#include "helpers/check.hpp"
#include "helpers/cli.hpp"

using cham::test::run;

// The basic commands with their exact output (the format follows the project text,
// decisions.md item 28).
int main() {
    cham::cli::CommandHandler handler;

    CHECK_EQ(run(handler, "CREATE 2 FIFO"), "Cache created successfully.\n");
    CHECK_EQ(run(handler, "PUT apple red"), "OK\n");
    CHECK_EQ(run(handler, "GET apple"), "HIT: red\n");
    CHECK_EQ(run(handler, "GET orange"), "MISS: key not found\n");

    CHECK_EQ(run(handler, "STATS"),
             "Mode: FIFO\n"
             "Capacity: 2\n"
             "Entries: 1\n"
             "Hits: 1\n"
             "Misses: 1\n"
             "Evictions: 0\n"
             "Hit rate: 50.00%\n");

    CHECK_EQ(run(handler, "REMOVE apple"), "OK  (removed)\n");
    CHECK_EQ(run(handler, "REMOVE apple"), "NOT PRESENT (no change)\n");

    // REMOVE is not an eviction (decisions.md item 3).
    CHECK_EQ(run(handler, "STATS"),
             "Mode: FIFO\n"
             "Capacity: 2\n"
             "Entries: 0\n"
             "Hits: 1\n"
             "Misses: 1\n"
             "Evictions: 0\n"
             "Hit rate: 50.00%\n");

    CHECK_EQ(run(handler, "CLEAR"), "Cache cleared. Statistics were reset.\n");
    CHECK_EQ(run(handler, "STATS"),
             "Mode: FIFO\n"
             "Capacity: 2\n"
             "Entries: 0\n"
             "Hits: 0\n"
             "Misses: 0\n"
             "Evictions: 0\n"
             "Hit rate: N/A\n");

    // An eviction is reported after OK.
    CHECK_EQ(run(handler, "CREATE 2 LRU"), "Cache created successfully.\n");
    CHECK_EQ(run(handler, "PUT A 1"), "OK\n");
    CHECK_EQ(run(handler, "PUT B 2"), "OK\n");
    CHECK_EQ(run(handler, "GET A"), "HIT: 1\n");
    CHECK_EQ(run(handler, "PUT C 3"), "OK  (evicted B)\n");

    // Wrong number of arguments: the message shows the usage.
    CHECK_EQ(run(handler, "GET"), "Error: Usage: GET <key>\n");
    CHECK_EQ(run(handler, "GET a b"), "Error: Usage: GET <key>\n");
    CHECK_EQ(run(handler, "REMOVE"), "Error: Usage: REMOVE <key>\n");
    CHECK_EQ(run(handler, "CLEAR now"), "Error: Usage: CLEAR\n");
    CHECK_EQ(run(handler, "STATS now"), "Error: Usage: STATS\n");
    CHECK_EQ(run(handler, "DISPLAY now"), "Error: Usage: DISPLAY\n");

    // An empty line does nothing.
    CHECK_EQ(run(handler, ""), "");
    CHECK_EQ(run(handler, "   "), "");

    CHECK_EQ(run(handler, "EXIT"), "Goodbye!\n");

    return 0;
}
