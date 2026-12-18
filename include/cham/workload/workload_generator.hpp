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


    // The Sequential Scan scenario of the project text: a hot set, then a scan where every
    // key is requested once ("scan_0", "scan_1", ...), then the hot set again. The three
    // parts have the same length (the last one takes the remainder). Hot keys are
    // "hot_0" ... "hot_<hotSetSize-1>", chosen at random with the seed.
    static std::vector<Request> hotSetScanHotSet(
        std::size_t requestCount,
        std::size_t hotSetSize,
        std::uint64_t seed
    );

    static std::vector<Request> hotSetScanHotSetWithWrites(
        std::size_t requestCount,
        std::size_t hotSetSize,
        std::uint64_t seed,
        std::size_t writePercentage = 20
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
