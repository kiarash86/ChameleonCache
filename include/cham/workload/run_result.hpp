#pragma once

#include <cstdint>
#include <optional>

namespace cham::workload {

struct RunResult {
    std::uint64_t totalRequests = 0;
    std::uint64_t hits = 0;
    std::uint64_t misses = 0;
    std::uint64_t evictions = 0;

    std::optional<double> hitRate;
    std::optional<double> missRate;
};

}