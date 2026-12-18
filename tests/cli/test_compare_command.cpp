#include "helpers/check.hpp"
#include "helpers/cli.hpp"
#include "cham/adaptive/adaptive_cache.hpp"
#include "cham/cli/command_handler.hpp"
#include "cham/workload/replayer.hpp"
#include "cham/workload/workload_generator.hpp"
#include "cham/workload/workload_io.hpp"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using cham::test::has;
using cham::test::rowOf;
using cham::test::run;

int main() {
    // Same requests as workloads/sample.txt. The test writes its own file so it does not
    // depend on the directory it is started from.
    const std::string filename = "compare_test_workload.txt";

    {
        std::ofstream file(filename);
        CHECK(file.is_open());

        file << "PUT apple red\n";
        file << "PUT banana yellow\n";
        file << "GET apple\n";
        file << "GET orange\n";
        file << "PUT orange orange\n";
        file << "GET banana\n";
        file << "REMOVE apple\n";
        file << "GET apple\n";
    }

    cham::cli::CommandHandler handler;
    run(handler, "CREATE 2 FIFO");

    const std::string result = run(handler, "COMPARE " + filename);

    CHECK(has(result, "Comparison completed successfully.\n"));

    // One row per policy: hits, misses, evictions, switches and hit rate. The ADAPTIVE
    // cache has seen fewer than W GETs, so it never evaluated and behaves like FIFO.
    using Row = std::vector<std::string>;
    CHECK(rowOf(result, "FIFO") == (Row{"FIFO", "2", "2", "1", "-", "50.00%"}));
    CHECK(rowOf(result, "LRU") == (Row{"LRU", "1", "3", "1", "-", "25.00%"}));
    CHECK(rowOf(result, "LFU") == (Row{"LFU", "1", "3", "1", "-", "25.00%"}));
    CHECK(rowOf(result, "ADAPTIVE") == (Row{"ADAPTIVE", "2", "2", "1", "0", "50.00%"}));

    // COMPARE must not change the cache or its statistics.
    CHECK_EQ(run(handler, "STATS"),
             "Mode: FIFO\n"
             "Capacity: 2\n"
             "Entries: 0\n"
             "Hits: 0\n"
             "Misses: 0\n"
             "Evictions: 0\n"
             "Hit rate: N/A\n");

    // Errors: no cache, a missing file and wrong usage.
    cham::cli::CommandHandler empty;
    CHECK_EQ(run(empty, "COMPARE " + filename), "Error: Create a cache first.\n");
    CHECK(has(run(handler, "COMPARE no_such_file.txt"), "Error: "));
    CHECK_EQ(run(handler, "COMPARE"), "Error: Usage: COMPARE <filename>\n");

    std::remove(filename.c_str());

    // A longer workload: the ADAPTIVE row has to match a direct run of an
    // AdaptiveCache (same capacity, default W and E), including its switches.
    {
        const std::string longFile = "compare_adaptive_workload.txt";
        const auto requests =
            cham::workload::WorkloadGenerator::changingHotSetWithWrites(
                3000, 8, 400, 11);
        cham::workload::WorkloadIO::save(longFile, requests);

        cham::adaptive::AdaptiveCache direct(5);
        cham::workload::Replayer::run(direct, requests);

        cham::cli::CommandHandler other;
        std::ostringstream ignored;
        other.execute("CREATE 5 LRU", ignored);

        std::ostringstream table;
        other.execute("COMPARE " + longFile, table);

        std::istringstream lines(table.str());
        std::string line;
        std::string adaptiveLine;
        while (std::getline(lines, line))
            if (line.rfind("ADAPTIVE", 0) == 0) adaptiveLine = line;

        CHECK(!adaptiveLine.empty());

        std::istringstream tokens(adaptiveLine);
        std::string name;
        unsigned long long hits = 0, misses = 0, evictions = 0, switches = 0;
        tokens >> name >> hits >> misses >> evictions >> switches;

        CHECK(hits == direct.stats().hits);
        CHECK(misses == direct.stats().misses);
        CHECK(evictions == direct.stats().evictions);
        CHECK(switches == direct.switches());

        // The fixed policies show "-" in the Switches column.
        std::istringstream again(table.str());
        while (std::getline(again, line))
            if (line.rfind("FIFO", 0) == 0)
                CHECK(line.find(" - ") != std::string::npos);

        std::remove(longFile.c_str());
    }

    return 0;
}
