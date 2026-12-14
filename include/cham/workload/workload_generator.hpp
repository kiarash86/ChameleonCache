#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "cham/workload/request.hpp"

namespace cham::workload {

class WorkloadGenerator {
public:
    static std::vector<Request> repeatedHotSet(
        std::size_t requestCount,
        std::size_t hotSetSize,
        std::uint64_t seed
    );

    static std::vector<Request> sequentialScan(
        std::size_t requestCount
    );

    static std::vector<Request> changingHotSet(
        std::size_t requestCount,
        std::size_t hotSetSize,
        std::size_t changeInterval,
        std::uint64_t seed
    );

    static std::vector<Request> repeatedHotSetWithWrites(
        std::size_t requestCount,
        std::size_t hotSetSize,
        std::size_t writeInterval,
        std::uint64_t seed
    );

    static std::vector<Request> sequentialScanWithWrites(
        std::size_t requestCount,
        std::size_t writeInterval
    );

    static std::vector<Request> changingHotSetWithWrites(
        std::size_t requestCount,
        std::size_t hotSetSize,
        std::size_t changeInterval,
        std::size_t writeInterval,
        std::uint64_t seed
    );
};

}