#include "helpers/check.hpp"
#include "helpers/cli.hpp"
#include "cham/adaptive/adaptive_cache.hpp"
#include "cham/cli/command_handler.hpp"

#include <sstream>
#include <string>

using cham::test::at;
using cham::test::has;
using cham::test::run;

int main() {
    // MODE ADAPTIVE keeps the order, the statistics and the LRU policy.
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 3 LRU");
        run(handler, "PUT a 1");
        run(handler, "PUT b 2");
        run(handler, "PUT c 3");
        run(handler, "GET a");     // hit; LRU order is now a, c, b
        auto before = run(handler, "DISPLAY");
        CHECK(at(before, "a : 1") < at(before, "c : 3"));
        CHECK(at(before, "c : 3") < at(before, "b : 2"));

        CHECK_EQ(run(handler, "MODE ADAPTIVE"), "Policy changed successfully.\n");

        CHECK_EQ(run(handler, "DISPLAY"),
                 "Mode: ADAPTIVE (active: LRU)\n"
                 "Order: recency order (LRU), most recently used first; the last entry is evicted next\n"
                 "Cache (3/3)\n"
                 "a : 1\n"
                 "c : 3\n"
                 "b : 2\n");

        CHECK_EQ(run(handler, "STATS"),
                 "Mode: ADAPTIVE\n"
                 "Capacity: 3\n"
                 "Entries: 3\n"
                 "Hits: 1\n"
                 "Misses: 0\n"
                 "Evictions: 0\n"
                 "Hit rate: 100.00%\n"
                 "Active policy: LRU\n"
                 "Switches: 0\n"
                 "Evaluations: 0\n");
    }

    // A FIFO cache stays FIFO, with its order.
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 3 FIFO");
        run(handler, "PUT a 1");
        run(handler, "PUT b 2");
        run(handler, "GET a");
        run(handler, "MODE ADAPTIVE");
        auto display = run(handler, "DISPLAY");
        CHECK(has(display, "Mode: ADAPTIVE (active: FIFO)"));
        CHECK(at(display, "b : 2") < at(display, "a : 1"));
        CHECK(has(run(handler, "STATS"), "Hits: 1"));
    }

    // From LFU the adaptive cache starts with its first policy (FIFO); entries
    // and statistics stay.
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 3 LFU");
        run(handler, "PUT a 1");
        run(handler, "PUT b 2");
        run(handler, "GET b");
        run(handler, "MODE ADAPTIVE");
        auto stats = run(handler, "STATS");
        CHECK(has(stats, "Active policy: FIFO"));
        CHECK(has(stats, "Hits: 1"));
        CHECK(has(stats, "Entries: 2"));
    }

    // ADAPTIVE -> LRU keeps order and statistics too, and the cache works after it.
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 3 FIFO");
        run(handler, "PUT a 1");
        run(handler, "PUT b 2");
        run(handler, "PUT c 3");
        run(handler, "GET a");
        run(handler, "MODE ADAPTIVE");
        run(handler, "MODE LRU");
        auto display = run(handler, "DISPLAY");
        CHECK(has(display, "Mode: LRU"));
        CHECK(at(display, "c : 3") < at(display, "b : 2"));
        CHECK(at(display, "b : 2") < at(display, "a : 1"));
        CHECK(has(run(handler, "STATS"), "Hits: 1"));
        CHECK(has(run(handler, "GET zzz"), "MISS: key not found"));
        CHECK(has(run(handler, "STATS"), "Misses: 1"));
    }

    // Same mode again: nothing changes.
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 2 ADAPTIVE");
        CHECK_EQ(run(handler, "MODE ADAPTIVE"), "Cache is already using this policy.\n");
    }

    // AdaptiveCache::adoptState directly: counters restart, capacity must match.
    {
        cham::adaptive::AdaptiveCache source(3);
        source.put("x", "1");
        source.get("x");

        cham::adaptive::AdaptiveCache target(3);
        target.adoptState(source);
        CHECK(target.size() == 1);
        CHECK(target.stats().hits == 1);
        CHECK(target.gets() == 0);
        CHECK(target.evaluations() == 0);

        cham::adaptive::AdaptiveCache other(5);
        bool threw = false;
        try {
            other.adoptState(source);
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        CHECK(threw);
        CHECK(other.size() == 0);
    }

    return 0;
}
