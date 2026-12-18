#include "cham/workload/workload_generator.hpp"

#include <random>
#include <stdexcept>
#include <string>

namespace cham::workload {

namespace {

std::vector<Request> hotScanHot(
    std::size_t requestCount,
    std::size_t hotSetSize,
    std::uint64_t seed,
    std::size_t writePercentage
) {
    if (hotSetSize == 0 || writePercentage > 100) {
        throw std::invalid_argument("Invalid hot set size or write percentage");
    }

    std::mt19937_64 generator(seed);
    std::uniform_int_distribution<std::size_t> hotDistribution(0, hotSetSize - 1);
    std::uniform_int_distribution<std::size_t> operationDistribution(0, 99);

    const std::size_t partLength = requestCount / 3;

    std::vector<Request> requests;
    requests.reserve(requestCount);

    for (std::size_t i = 0; i < requestCount; ++i) {
        const bool scanning = i >= partLength && i < 2 * partLength;

        const auto key = scanning
            ? "scan_" + std::to_string(i - partLength)
            : "hot_" + std::to_string(hotDistribution(generator));

        // With 0 percent writes no random number is used for the operation.
        if (writePercentage > 0 && operationDistribution(generator) < writePercentage) {
            requests.push_back({Request::Op::PUT, key, "value_" + std::to_string(i)});
        } else {
            requests.push_back({Request::Op::GET, key, ""});
        }
    }

    return requests;
}

} // namespace

std::vector<Request> WorkloadGenerator::hotSetScanHotSet(
    std::size_t requestCount,
    std::size_t hotSetSize,
    std::uint64_t seed
) {
    return hotScanHot(requestCount, hotSetSize, seed, 0);
}

std::vector<Request> WorkloadGenerator::hotSetScanHotSetWithWrites(
    std::size_t requestCount,
    std::size_t hotSetSize,
    std::uint64_t seed,
    std::size_t writePercentage
) {
    return hotScanHot(requestCount, hotSetSize, seed, writePercentage);
}

std::vector<Request> WorkloadGenerator::repeatedHotSet(
    std::size_t requestCount,
    std::size_t hotSetSize,
    std::uint64_t seed
) {
    if (hotSetSize == 0) {
        throw std::invalid_argument("Hot set size must be positive");
    }

    std::mt19937_64 generator(seed);
    std::uniform_int_distribution<std::size_t> distribution(0, hotSetSize - 1);

    std::vector<Request> requests;
    requests.reserve(requestCount);

    for (std::size_t i = 0; i < requestCount; ++i) {
        const auto key = "key_" + std::to_string(distribution(generator));
        requests.push_back({Request::Op::GET, key, ""});
    }

    return requests;
}

std::vector<Request> WorkloadGenerator::sequentialScan(
    std::size_t requestCount,
    std::size_t keySpace,
    std::uint64_t seed
) {
    if (keySpace == 0) {
        throw std::invalid_argument("Key space must be positive");
    }

    std::mt19937_64 generator(seed);
    std::uniform_int_distribution<std::size_t> startDistribution(0, keySpace - 1);

    const auto start = startDistribution(generator);

    std::vector<Request> requests;
    requests.reserve(requestCount);

    for (std::size_t i = 0; i < requestCount; ++i) {
        const auto key = "key_" + std::to_string((start + i) % keySpace);
        requests.push_back({Request::Op::GET, key, ""});
    }

    return requests;
}

std::vector<Request> WorkloadGenerator::changingHotSet(
    std::size_t requestCount,
    std::size_t hotSetSize,
    std::size_t phaseLength,
    std::uint64_t seed
) {
    if (hotSetSize == 0 || phaseLength == 0) {
        throw std::invalid_argument("Hot set size and phase length must be positive");
    }

    std::mt19937_64 generator(seed);
    std::uniform_int_distribution<std::size_t> distribution(0, hotSetSize - 1);

    std::vector<Request> requests;
    requests.reserve(requestCount);

    for (std::size_t i = 0; i < requestCount; ++i) {
        const auto phase = i / phaseLength;
        const auto keyNumber = phase * hotSetSize + distribution(generator);
        const auto key = "key_" + std::to_string(keyNumber);

        requests.push_back({Request::Op::GET, key, ""});
    }

    return requests;
}


std::vector<Request> WorkloadGenerator::repeatedHotSetWithWrites(
    std::size_t requestCount,
    std::size_t hotSetSize,
    std::uint64_t seed,
    std::size_t writePercentage
) {
    if (hotSetSize == 0 || writePercentage > 100) {
        throw std::invalid_argument("Invalid hot set size or write percentage");
    }

    std::mt19937_64 generator(seed);
    std::uniform_int_distribution<std::size_t> keyDistribution(0, hotSetSize - 1);
    std::uniform_int_distribution<std::size_t> operationDistribution(0, 99);

    std::vector<Request> requests;
    requests.reserve(requestCount);

    for (std::size_t i = 0; i < requestCount; ++i) {
        const auto key = "key_" + std::to_string(keyDistribution(generator));

        if (operationDistribution(generator) < writePercentage) {
            requests.push_back({Request::Op::PUT, key, "value_" + std::to_string(i)});
        } else {
            requests.push_back({Request::Op::GET, key, ""});
        }
    }

    return requests;
}

std::vector<Request> WorkloadGenerator::sequentialScanWithWrites(
    std::size_t requestCount,
    std::size_t keySpace,
    std::uint64_t seed,
    std::size_t writePercentage
) {
    if (keySpace == 0 || writePercentage > 100) {
        throw std::invalid_argument("Invalid key space or write percentage");
    }

    std::mt19937_64 generator(seed);
    std::uniform_int_distribution<std::size_t> startDistribution(0, keySpace - 1);
    std::uniform_int_distribution<std::size_t> operationDistribution(0, 99);

    const auto start = startDistribution(generator);

    std::vector<Request> requests;
    requests.reserve(requestCount);

    for (std::size_t i = 0; i < requestCount; ++i) {
        const auto key = "key_" + std::to_string((start + i) % keySpace);

        if (operationDistribution(generator) < writePercentage) {
            requests.push_back({Request::Op::PUT, key, "value_" + std::to_string(i)});
        } else {
            requests.push_back({Request::Op::GET, key, ""});
        }
    }

    return requests;
}

std::vector<Request> WorkloadGenerator::changingHotSetWithWrites(
    std::size_t requestCount,
    std::size_t hotSetSize,
    std::size_t phaseLength,
    std::uint64_t seed,
    std::size_t writePercentage
) {
    if (hotSetSize == 0 || phaseLength == 0 || writePercentage > 100) {
        throw std::invalid_argument("Invalid changing hot set parameters");
    }

    std::mt19937_64 generator(seed);
    std::uniform_int_distribution<std::size_t> keyDistribution(0, hotSetSize - 1);
    std::uniform_int_distribution<std::size_t> operationDistribution(0, 99);

    std::vector<Request> requests;
    requests.reserve(requestCount);

    for (std::size_t i = 0; i < requestCount; ++i) {
        const auto phase = i / phaseLength;
        const auto keyNumber = phase * hotSetSize + keyDistribution(generator);
        const auto key = "key_" + std::to_string(keyNumber);

        if (operationDistribution(generator) < writePercentage) {
            requests.push_back({Request::Op::PUT, key, "value_" + std::to_string(i)});
        } else {
            requests.push_back({Request::Op::GET, key, ""});
        }
    }

    return requests;
}

} // namespace cham::workload
