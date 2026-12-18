#include "helpers/check.hpp"
#include "cham/cli/command_handler.hpp"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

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

    std::remove(filename.c_str());

    return 0;
}
