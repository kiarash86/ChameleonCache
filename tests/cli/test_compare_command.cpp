#include "helpers/check.hpp"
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
    std::ostringstream output;

    handler.execute("CREATE 2 FIFO", output);

    output.str("");
    output.clear();

    handler.execute("COMPARE " + filename, output);

    std::string result = output.str();

    CHECK(result.find("Comparison completed successfully") != std::string::npos);
    CHECK(result.find("FIFO") != std::string::npos);
    CHECK(result.find("LRU") != std::string::npos);
    CHECK(result.find("LFU") != std::string::npos);
    CHECK(result.find("50.00%") != std::string::npos);
    CHECK(result.find("25.00%") != std::string::npos);

    output.str("");
    output.clear();

    handler.execute("STATS", output);

    // COMPARE must not change the statistics of the main cache.
    CHECK(output.str().find("Hits: 0") != std::string::npos);
    CHECK(output.str().find("Misses: 0") != std::string::npos);

    CHECK(result.find("ADAPTIVE") != std::string::npos);
    CHECK(result.find("Switches") != std::string::npos);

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
