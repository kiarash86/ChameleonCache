#include "helpers/check.hpp"
#include "cham/cli/command_handler.hpp"
#include "cham/workload/workload_io.hpp"

#include <cstdio>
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

// Position of a part in the text; npos when it is missing.
std::size_t at(const std::string& text, const std::string& part) {
    return text.find(part);
}

} // namespace

int main() {
    // DISPLAY: FIFO shows the mode, the direction and the newest entry first.
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 3 FIFO");
        run(handler, "PUT a 1");
        run(handler, "PUT b 2");
        run(handler, "PUT c 3");
        auto display = run(handler, "DISPLAY");
        CHECK(has(display, "Mode: FIFO"));
        CHECK(has(display, "insertion order (FIFO), newest first"));
        CHECK(has(display, "Cache (3/3)"));
        CHECK(at(display, "c : 3") < at(display, "b : 2"));
        CHECK(at(display, "b : 2") < at(display, "a : 1"));
    }

    // DISPLAY: LRU puts the most recently used entry first.
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 3 LRU");
        run(handler, "PUT a 1");
        run(handler, "PUT b 2");
        run(handler, "PUT c 3");
        run(handler, "GET a");
        auto display = run(handler, "DISPLAY");
        CHECK(has(display, "Mode: LRU"));
        CHECK(has(display, "recency order (LRU), most recently used first"));
        CHECK(at(display, "a : 1") < at(display, "c : 3"));
        CHECK(at(display, "c : 3") < at(display, "b : 2"));
    }

    // DISPLAY: LFU and ADAPTIVE.
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 3 LFU");
        auto display = run(handler, "DISPLAY");
        CHECK(has(display, "Mode: LFU"));
        CHECK(has(display, "frequency order (LFU)"));
        CHECK(has(display, "Cache (0/3)"));
    }
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 3 ADAPTIVE");
        auto display = run(handler, "DISPLAY");
        CHECK(has(display, "Mode: ADAPTIVE (active: FIFO)"));
        CHECK(has(display, "insertion order (FIFO), newest first"));
    }

    // SEED works before any cache exists and is kept.
    {
        cham::cli::CommandHandler handler;
        CHECK(has(run(handler, "SEED 7"), "Seed set to 7"));
        CHECK(handler.seed() == 7);
        CHECK(has(run(handler, "SEED 7x"), "Error"));
        CHECK(has(run(handler, "SEED"), "Usage: SEED"));
        CHECK(handler.seed() == 7);
        // Other commands still need a cache.
        CHECK(has(run(handler, "PUT a 1"), "Create a cache first"));
    }

    // GENERATE: the same seed gives the same file, a different seed another one,
    // and the file can be replayed.
    {
        const std::string first = "gen_test_first.txt";
        const std::string second = "gen_test_second.txt";
        const std::string third = "gen_test_third.txt";

        cham::cli::CommandHandler handler;
        run(handler, "SEED 123");
        auto result = run(handler, "GENERATE HOTSET 200 5 " + first);
        CHECK(has(result, "Workload generated successfully"));
        CHECK(has(result, "Seed: 123"));
        CHECK(has(result, "Requests written: 200"));

        run(handler, "SEED 123");
        run(handler, "GENERATE HOTSET 200 5 " + second);
        run(handler, "SEED 124");
        run(handler, "GENERATE HOTSET 200 5 " + third);

        auto a = cham::workload::WorkloadIO::load(first);
        auto b = cham::workload::WorkloadIO::load(second);
        auto c = cham::workload::WorkloadIO::load(third);
        CHECK(a.size() == 200);
        CHECK(b.size() == 200);
        bool sameAB = true;
        bool sameAC = true;
        for (std::size_t i = 0; i < a.size(); ++i) {
            if (a[i].key != b[i].key || a[i].op != b[i].op) sameAB = false;
            if (a[i].key != c[i].key || a[i].op != c[i].op) sameAC = false;
        }
        CHECK(sameAB);
        CHECK(!sameAC);

        run(handler, "CREATE 3 LRU");
        auto replay = run(handler, "REPLAY " + first);
        CHECK(has(replay, "Replay completed successfully"));
        CHECK(has(replay, "Requests processed: 200"));

        CHECK(has(run(handler, "GENERATE SCAN 60 3 " + first), "Requests written: 60"));

        // SCAN is Hot Set, Scan, Hot Set: the middle third has only scan keys.
        auto scan = cham::workload::WorkloadIO::load(first);
        CHECK(scan.size() == 60);
        CHECK(scan[0].key.rfind("hot_", 0) == 0);
        CHECK(scan[30].key.rfind("scan_", 0) == 0);
        CHECK(scan[59].key.rfind("hot_", 0) == 0);
        CHECK(has(run(handler, "GENERATE CHANGING 60 4 20 " + first),
                  "Requests written: 60"));

        std::remove(first.c_str());
        std::remove(second.c_str());
        std::remove(third.c_str());
    }

    // GENERATE reports bad input instead of crashing.
    {
        cham::cli::CommandHandler handler;
        CHECK(has(run(handler, "GENERATE"), "Usage: GENERATE"));
        CHECK(has(run(handler, "GENERATE ZIPF 10 5 x.txt"), "Usage: GENERATE"));
        CHECK(has(run(handler, "GENERATE HOTSET 10"), "Usage: GENERATE"));
        CHECK(has(run(handler, "GENERATE HOTSET abc 5 x.txt"), "Error"));
        CHECK(has(run(handler, "GENERATE HOTSET 10 0 x.txt"), "Error"));
        CHECK(has(run(handler, "GENERATE HOTSET 10 5 /no_such_dir/x.txt"), "Error"));
    }

    return 0;
}
