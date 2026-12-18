#include "cham/report/comparison_report.hpp"

#include <iomanip>
#include <sstream>

namespace cham::report {

void ComparisonReport::addResult(
    cham::core::PolicyType policy,
    const cham::core::CacheStats& stats,
    std::optional<std::uint64_t> switches
) {
    results_.push_back({policy, stats, switches});
}

const std::vector<PolicyResult>&
ComparisonReport::results() const noexcept {
    return results_;
}

std::string ComparisonReport::toString() const {
    std::ostringstream output;

    output << "\n============== Cache Comparison ==============\n";
    output << std::left
           << std::setw(12) << "Policy"
           << std::setw(12) << "Hits"
           << std::setw(12) << "Misses"
           << std::setw(12) << "Evictions"
           << std::setw(12) << "Switches"
           << "Hit Rate\n";

    for (const auto& result : results_) {
        std::string policyName;

        switch (result.policy) {
            case cham::core::PolicyType::FIFO:
                policyName = "FIFO";
                break;
            case cham::core::PolicyType::LRU:
                policyName = "LRU";
                break;
            case cham::core::PolicyType::LFU:
                policyName = "LFU";
                break;
            case cham::core::PolicyType::ADAPTIVE:
                policyName = "ADAPTIVE";
                break;
        }

        output << std::left
               << std::setw(12) << policyName
               << std::setw(12) << result.stats.hits
               << std::setw(12) << result.stats.misses
               << std::setw(12) << result.stats.evictions;

        if (result.switches.has_value())
            output << std::setw(12) << *result.switches;
        else
            output << std::setw(12) << "-";

        const auto rate = result.stats.hitRate();

        if (rate.has_value()) {
            output << std::fixed << std::setprecision(2)
                   << (*rate * 100.0) << "%";
        } else {
            output << "N/A";
        }

        output << '\n';
    }

    output << "==============================================\n";

    return output.str();
}

} // namespace cham::report
