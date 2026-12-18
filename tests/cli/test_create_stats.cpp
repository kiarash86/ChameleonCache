#include "helpers/check.hpp"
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

} // namespace

int main() {
    // CREATE with capacity only: the policy defaults to FIFO.
    {
        cham::cli::CommandHandler handler;
        CHECK(has(run(handler, "CREATE 3"), "successfully"));
        auto stats = run(handler, "STATS");
        CHECK(has(stats, "Mode: FIFO"));
        CHECK(has(stats, "Capacity: 3"));
        CHECK(has(stats, "Entries: 0"));
    }

    // CREATE with an explicit policy still works, and STATS shows the mode.
    {
        cham::cli::CommandHandler handler;
        CHECK(has(run(handler, "CREATE 4 LRU"), "successfully"));
        CHECK(has(run(handler, "STATS"), "Mode: LRU"));
    }
    {
        cham::cli::CommandHandler handler;
        CHECK(has(run(handler, "CREATE 4 LFU"), "successfully"));
        CHECK(has(run(handler, "STATS"), "Mode: LFU"));
    }

    // Entries follows the number of stored keys.
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 3");
        run(handler, "PUT a 1");
        run(handler, "PUT b 2");
        auto stats = run(handler, "STATS");
        CHECK(has(stats, "Entries: 2"));
        CHECK(has(stats, "Capacity: 3"));
        run(handler, "PUT c 3");
        run(handler, "PUT d 4");
        stats = run(handler, "STATS");
        CHECK(has(stats, "Entries: 3"));
        CHECK(has(stats, "Evictions: 1"));
    }

    // Adaptive: mode and the active policy are both shown.
    {
        cham::cli::CommandHandler handler;
        CHECK(has(run(handler, "CREATE 3 ADAPTIVE"), "successfully"));
        auto stats = run(handler, "STATS");
        CHECK(has(stats, "Mode: ADAPTIVE"));
        CHECK(has(stats, "Active policy: FIFO"));
        CHECK(has(stats, "Switches: 0"));
        CHECK(has(stats, "Evaluations: 0"));
    }

    // Bad usage still reports an error.
    {
        cham::cli::CommandHandler handler;
        CHECK(has(run(handler, "CREATE"), "Usage: CREATE"));
        CHECK(has(run(handler, "CREATE 3 FIFO extra"), "Usage: CREATE"));
        CHECK(has(run(handler, "CREATE 0"), "Error"));
    }

    return 0;
}
