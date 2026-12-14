#include "cham/report/comparison_report.hpp"
#include "helpers/check.hpp"

#include <string>
#include <vector>

using namespace cham;

int main() {
    workload::RunResult fifo;
    fifo.hits = 8;
    fifo.misses = 2;
    fifo.evictions = 1;
    fifo.hitRate = 0.8;

    workload::RunResult lru;
    lru.hits = 9;
    lru.misses = 1;
    lru.evictions = 0;
    lru.hitRate = 0.9;

    workload::RunResult lfu;
    lfu.hits = 7;
    lfu.misses = 3;
    lfu.evictions = 2;
    lfu.hitRate = 0.7;

    std::vector<report::ComparisonEntry> entries = {
        {core::PolicyType::FIFO, fifo},
        {core::PolicyType::LRU, lru},
        {core::PolicyType::LFU, lfu}
    };

    std::string output = report::ComparisonReport::format(entries);

    CHECK(output.find("FIFO") != std::string::npos);
    CHECK(output.find("LRU") != std::string::npos);
    CHECK(output.find("LFU") != std::string::npos);
    CHECK(output.find("80.00%") != std::string::npos);
    CHECK(output.find("90.00%") != std::string::npos);
    CHECK(output.find("70.00%") != std::string::npos);

    return 0;
}