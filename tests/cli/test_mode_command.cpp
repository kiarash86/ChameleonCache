#include "helpers/check.hpp"
#include "helpers/cli.hpp"

using cham::test::run;

// MODE changes the policy and keeps the entries, their order and the statistics
// (decisions.md items 5, 14 and 23).
int main() {
    cham::cli::CommandHandler handler;

    run(handler, "CREATE 2 FIFO");
    run(handler, "PUT apple red");
    run(handler, "PUT banana yellow");

    CHECK_EQ(run(handler, "MODE LRU"), "Policy changed successfully.\n");
    CHECK_EQ(run(handler, "DISPLAY"),
             "Mode: LRU\n"
             "Order: recency order (LRU), most recently used first; the last entry is evicted next\n"
             "Cache (2/2)\n"
             "banana : yellow\n"
             "apple : red\n");
    CHECK_EQ(run(handler, "GET apple"), "HIT: red\n");

    CHECK_EQ(run(handler, "MODE LFU"), "Policy changed successfully.\n");
    // LFU: apple was used once with GET, so it has the higher frequency and comes first.
    CHECK_EQ(run(handler, "DISPLAY"),
             "Mode: LFU\n"
             "Order: frequency order (LFU), most frequently used first; the last entry is evicted next\n"
             "Cache (2/2)\n"
             "apple : red\n"
             "banana : yellow\n");
    CHECK_EQ(run(handler, "GET banana"), "HIT: yellow\n");

    CHECK_EQ(run(handler, "MODE ADAPTIVE"), "Policy changed successfully.\n");
    CHECK_EQ(run(handler, "GET apple"), "HIT: red\n");

    CHECK_EQ(run(handler, "MODE FIFO"), "Policy changed successfully.\n");
    CHECK_EQ(run(handler, "GET banana"), "HIT: yellow\n");

    // The statistics were kept through all the changes: 4 GETs, all hits.
    CHECK_EQ(run(handler, "STATS"),
             "Mode: FIFO\n"
             "Capacity: 2\n"
             "Entries: 2\n"
             "Hits: 4\n"
             "Misses: 0\n"
             "Evictions: 0\n"
             "Hit rate: 100.00%\n");

    // The same policy again changes nothing; a wrong name is reported.
    CHECK_EQ(run(handler, "MODE FIFO"), "Cache is already using this policy.\n");
    CHECK_EQ(run(handler, "MODE LIFO"),
             "Error: Unknown policy: LIFO (expected FIFO, LRU, LFU or ADAPTIVE)\n");
    CHECK_EQ(run(handler, "MODE"), "Error: Usage: MODE <FIFO|LRU|LFU|ADAPTIVE>\n");

    // MODE needs a cache.
    cham::cli::CommandHandler empty;
    CHECK_EQ(run(empty, "MODE LRU"), "Error: Create a cache first.\n");

    return 0;
}
