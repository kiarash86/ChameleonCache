#pragma once

#include "cham/core/CacheStats.hpp"
#include "cham/core/PolicyType.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace cham::report {

struct PolicyResult {
    cham::core::PolicyType policy;
    cham::core::CacheStats stats;
    // Number of policy changes decided by the adaptive cache; empty for the
    // fixed policies (shown as "-").
    std::optional<std::uint64_t> switches;
};

class ComparisonReport {
public:
    void addResult(
        cham::core::PolicyType policy,
        const cham::core::CacheStats& stats,
        std::optional<std::uint64_t> switches = std::nullopt
    );

    const std::vector<PolicyResult>& results() const noexcept;

    std::string toString() const;

private:
    std::vector<PolicyResult> results_;
};

} // namespace cham::report
