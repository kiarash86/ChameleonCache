#include "helpers/check.hpp"
#include "cham/cli/command_handler.hpp"

#include <sstream>
#include <string>

int main() {
    cham::cli::CommandHandler handler;
    std::ostringstream output;

    handler.execute("CREATE 2 FIFO", output);

    output.str("");
    output.clear();

    handler.execute("COMPARE ../../workloads/sample.txt", output);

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

    // COMPARE نباید آمار کش اصلی را تغییر دهد.
    CHECK(output.str().find("Hits: 0") != std::string::npos);
    CHECK(output.str().find("Misses: 0") != std::string::npos);

    return 0;
}
