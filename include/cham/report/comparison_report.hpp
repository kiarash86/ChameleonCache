#pragma once

#include "cham/core/CacheStats.hpp"
#include "cham/core/PolicyType.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace cham::report {

struct PolicyResult {
    cham::core::PolicyType policy;
    cham::core::CacheStats stats;
};

class ComparisonReport {
public:
    void addResult(
        cham::core::PolicyType policy,
        const cham::core::CacheStats& stats
    );

    const std::vector<PolicyResult>& results() const noexcept;

    std::string toString() const;

private:
    std::vector<PolicyResult> results_;
};

} // namespace cham::report
