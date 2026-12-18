#pragma once

#include "cham/workload/request.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace cham::workload {

class WorkloadGenerator {
public:
    static std::vector<Request> repeatedHotSet(
        std::size_t requestCount,
        std::size_t hotSetSize,
        std::uint64_t seed
    );

    static std::vector<Request> sequentialScan(
        std::size_t requestCount,
        std::size_t keySpace,
        std::uint64_t seed
    );

    static std::vector<Request> changingHotSet(
        std::size_t requestCount,
        std::size_t hotSetSize,
        std::size_t phaseLength,
        std::uint64_t seed
    );


    static std::vector<Request> repeatedHotSetWithWrites(
    std::size_t requestCount,
    std::size_t hotSetSize,
    std::uint64_t seed,
    std::size_t writePercentage = 20
    );

    static std::vector<Request> sequentialScanWithWrites(
        std::size_t requestCount,
        std::size_t keySpace,
        std::uint64_t seed,
        std::size_t writePercentage = 20
    );

    static std::vector<Request> changingHotSetWithWrites(
        std::size_t requestCount,
        std::size_t hotSetSize,
        std::size_t phaseLength,
        std::uint64_t seed,
        std::size_t writePercentage = 20
    );
};

} // namespace cham::workload
