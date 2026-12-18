#include "helpers/check.hpp"
#include "cham/adaptive/adaptive_cache.hpp"
#include "cham/cli/command_handler.hpp"

#include <sstream>
#include <string>

namespace {

std::string run(cham::cli::CommandHandler& handler, const std::string& line) {
    std::ostringstream output;
    handler.execute(line, output);
    return output.str();
}

bool has(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

std::size_t at(const std::string& text, const std::string& part) {
    return text.find(part);
}

} // namespace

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

        CHECK(has(run(handler, "MODE ADAPTIVE"), "Policy changed successfully"));

        auto display = run(handler, "DISPLAY");
        CHECK(has(display, "Mode: ADAPTIVE (active: LRU)"));
        CHECK(at(display, "a : 1") < at(display, "c : 3"));
        CHECK(at(display, "c : 3") < at(display, "b : 2"));

        auto stats = run(handler, "STATS");
        CHECK(has(stats, "Hits: 1"));
        CHECK(has(stats, "Entries: 3"));
        CHECK(has(stats, "Active policy: LRU"));
        CHECK(has(stats, "Switches: 0"));
        CHECK(has(stats, "Evaluations: 0"));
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
        CHECK(has(run(handler, "MODE ADAPTIVE"), "already using"));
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
