#pragma once

#include <string>
#include <vector>

#include "cham/core/PolicyType.hpp"
#include "cham/workload/run_result.hpp"

namespace cham::report {

struct ComparisonEntry {
    core::PolicyType policy;
    workload::RunResult result;
};

class ComparisonReport {
public:
    static std::string format(
        const std::vector<ComparisonEntry>& entries
    );
};

}