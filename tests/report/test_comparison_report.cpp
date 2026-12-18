#include "helpers/check.hpp"
#include "cham/report/comparison_report.hpp"

#include <string>

int main() {
    cham::report::ComparisonReport report;

    cham::core::CacheStats fifo;
    fifo.hits = 8;
    fifo.misses = 2;
    fifo.evictions = 1;

    cham::core::CacheStats lru;
    lru.hits = 6;
    lru.misses = 4;
    lru.evictions = 2;

    report.addResult(cham::core::PolicyType::FIFO, fifo);
    report.addResult(cham::core::PolicyType::LRU, lru);

    CHECK(report.results().size() == 2);

    const std::string text = report.toString();

    CHECK(text.find("FIFO") != std::string::npos);
    CHECK(text.find("LRU") != std::string::npos);
    CHECK(text.find("80.00%") != std::string::npos);
    CHECK(text.find("60.00%") != std::string::npos);

    cham::core::CacheStats empty;
    report.addResult(cham::core::PolicyType::LFU, empty);

    CHECK(report.toString().find("N/A") != std::string::npos);

    // Switches: a number for ADAPTIVE, "-" for the fixed policies.
    {
        cham::report::ComparisonReport adaptiveReport;
        cham::core::CacheStats stats;
        stats.hits = 3;
        stats.misses = 1;

        adaptiveReport.addResult(cham::core::PolicyType::FIFO, stats);
        adaptiveReport.addResult(cham::core::PolicyType::ADAPTIVE, stats, 7);

        CHECK(!adaptiveReport.results()[0].switches.has_value());
        CHECK(adaptiveReport.results()[1].switches == 7);

        const std::string table = adaptiveReport.toString();
        CHECK(table.find("Switches") != std::string::npos);
        CHECK(table.find("ADAPTIVE") != std::string::npos);
    }

    return 0;
}
