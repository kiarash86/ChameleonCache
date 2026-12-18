#include "helpers/check.hpp"
#include "helpers/cli.hpp"

#include "cham/core/lfu_cache.hpp"
#include "cham/workload/replayer.hpp"
#include "cham/workload/workload_generator.hpp"
#include "cham/workload/workload_io.hpp"

#include <cstdio>
#include <string>
#include <vector>

using cham::test::has;
using cham::test::rowOf;
using cham::test::run;

// LFU through the CLI (decisions.md items 11 to 14): a new entry has frequency 1, only a
// successful GET raises it, the lowest frequency is evicted, and ties go to the least
// recently used entry.
int main() {
    // The entry with the lowest frequency is the next victim; DISPLAY shows it last.
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 3 LFU");
        run(handler, "PUT a 1");
        run(handler, "PUT b 2");
        run(handler, "PUT c 3");
        run(handler, "GET a");
        run(handler, "GET a");
        run(handler, "GET b");

        // Frequencies: a = 3, b = 2, c = 1.
        CHECK_EQ(run(handler, "DISPLAY"),
                 "Mode: LFU\n"
                 "Order: frequency order (LFU), most frequently used first; the last entry is "
                 "evicted next\n"
                 "Cache (3/3)\n"
                 "a : 1\n"
                 "b : 2\n"
                 "c : 3\n");

        CHECK_EQ(run(handler, "PUT d 4"), "OK  (evicted c)\n");
        CHECK_EQ(run(handler, "GET c"), "MISS: key not found\n");
        CHECK_EQ(run(handler, "GET d"), "HIT: 4\n");
    }

    // Equal frequencies: the least recently used entry goes first.
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 3 LFU");
        run(handler, "PUT x 1");
        run(handler, "PUT y 2");
        run(handler, "PUT z 3");

        CHECK_EQ(run(handler, "PUT w 4"), "OK  (evicted x)\n");
        CHECK_EQ(run(handler, "PUT v 5"), "OK  (evicted y)\n");
    }

    // PUT on an existing key changes the value and counts as a use for recency, but does
    // not raise the frequency (item 11).
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 2 LFU");
        run(handler, "PUT a 1");
        run(handler, "PUT b 2");
        CHECK_EQ(run(handler, "PUT a 9"), "OK\n");
        CHECK_EQ(run(handler, "PUT c 3"), "OK  (evicted b)\n");
        CHECK_EQ(run(handler, "GET a"), "HIT: 9\n");
    }

    // REMOVE drops the entry with its frequency and is not an eviction (item 12).
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 2 LFU");
        run(handler, "PUT a 1");
        run(handler, "GET a");
        CHECK_EQ(run(handler, "REMOVE a"), "OK  (removed)\n");
        CHECK_EQ(run(handler, "PUT a 2"), "OK\n");
        run(handler, "PUT b 3");
        run(handler, "GET b");
        // "a" came back with frequency 1, so it is the victim, not "b".
        CHECK_EQ(run(handler, "PUT c 4"), "OK  (evicted a)\n");
        CHECK(has(run(handler, "STATS"), "Evictions: 1\n"));
    }

    // STATS and CLEAR work for LFU too.
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 2 LFU");
        run(handler, "PUT a 1");
        run(handler, "GET a");
        run(handler, "GET b");
        CHECK_EQ(run(handler, "STATS"),
                 "Mode: LFU\n"
                 "Capacity: 2\n"
                 "Entries: 1\n"
                 "Hits: 1\n"
                 "Misses: 1\n"
                 "Evictions: 0\n"
                 "Hit rate: 50.00%\n");

        run(handler, "CLEAR");
        CHECK_EQ(run(handler, "DISPLAY"),
                 "Mode: LFU\n"
                 "Order: frequency order (LFU), most frequently used first; the last entry is "
                 "evicted next\n"
                 "Cache (0/2)\n");
    }

    // MODE with LFU: FIFO or LRU -> LFU gives every entry frequency 1 and keeps the order
    // (the last entry is evicted first); LFU -> FIFO keeps the entries.
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 3 LRU");
        run(handler, "PUT a 1");
        run(handler, "PUT b 2");
        run(handler, "PUT c 3");
        CHECK_EQ(run(handler, "MODE LFU"), "Policy changed successfully.\n");
        CHECK_EQ(run(handler, "DISPLAY"),
                 "Mode: LFU\n"
                 "Order: frequency order (LFU), most frequently used first; the last entry is "
                 "evicted next\n"
                 "Cache (3/3)\n"
                 "c : 3\n"
                 "b : 2\n"
                 "a : 1\n");
        CHECK_EQ(run(handler, "PUT d 4"), "OK  (evicted a)\n");

        run(handler, "GET b");
        CHECK_EQ(run(handler, "MODE FIFO"), "Policy changed successfully.\n");
        CHECK_EQ(run(handler, "DISPLAY"),
                 "Mode: FIFO\n"
                 "Order: insertion order (FIFO), newest first; the last entry is evicted next\n"
                 "Cache (3/3)\n"
                 "b : 2\n"
                 "d : 4\n"
                 "c : 3\n");
    }

    // REPLAY and COMPARE agree with a direct run of an LFU cache.
    {
        const std::string filename = "lfu_cli_workload.txt";
        const auto requests =
            cham::workload::WorkloadGenerator::repeatedHotSetWithWrites(2000, 12, 5);
        cham::workload::WorkloadIO::save(filename, requests);

        cham::core::LfuCache direct(6);
        cham::workload::Replayer::run(direct, requests);

        cham::cli::CommandHandler handler;
        run(handler, "CREATE 6 LFU");
        const auto replay = run(handler, "REPLAY " + filename);
        CHECK(has(replay, "Hits: " + std::to_string(direct.stats().hits) + "\n"));
        CHECK(has(replay, "Misses: " + std::to_string(direct.stats().misses) + "\n"));
        CHECK(has(replay, "Evictions: " + std::to_string(direct.stats().evictions) + "\n"));

        const auto table = run(handler, "COMPARE " + filename);
        const std::vector<std::string> row = rowOf(table, "LFU");
        CHECK(row.size() == 6);
        CHECK_EQ(row[1], std::to_string(direct.stats().hits));
        CHECK_EQ(row[2], std::to_string(direct.stats().misses));
        CHECK_EQ(row[3], std::to_string(direct.stats().evictions));
        CHECK_EQ(row[4], "-");

        std::remove(filename.c_str());
    }

    return 0;
}
