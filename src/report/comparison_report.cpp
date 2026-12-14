#include "cham/report/comparison_report.hpp"

#include <iomanip>
#include <sstream>

namespace cham::report {

std::string ComparisonReport::format(
    const std::vector<ComparisonEntry>& entries
) {
    std::ostringstream stream;

    stream << "========== CACHE COMPARISON ==========\n";

    stream << std::left
           << std::setw(12) << "Policy"
           << std::setw(12) << "Hits"
           << std::setw(12) << "Misses"
           << std::setw(12) << "Evictions"
           << "Hit Rate\n";

    stream << "----------------------------------------------------------\n";

    for (const auto& entry : entries) {
        std::string policy;

        switch (entry.policy) {
            case core::PolicyType::FIFO:
                policy = "FIFO";
                break;

            case core::PolicyType::LRU:
                policy = "LRU";
                break;

            case core::PolicyType::LFU:
                policy = "LFU";
                break;

            default:
                policy = "UNKNOWN";
                break;
        }

        stream << std::left
               << std::setw(12) << policy
               << std::setw(12) << entry.result.hits
               << std::setw(12) << entry.result.misses
               << std::setw(12) << entry.result.evictions;

        if (entry.result.hitRate) {
            stream << std::fixed << std::setprecision(2)
                   << (*entry.result.hitRate * 100.0) << "%";
        } else {
            stream << "N/A";
        }

        stream << '\n';
    }

    stream << "======================================\n";

    return stream.str();
}

}
