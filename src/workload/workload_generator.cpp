#include "cham/workload/workload_generator.hpp"

#include <random>
#include <string>
#include <stdexcept>

namespace cham::workload {

std::vector<Request> WorkloadGenerator::repeatedHotSet(
    std::size_t requestCount,
    std::size_t hotSetSize,
    std::uint64_t seed
) {
    std::vector<Request> requests;

    if (hotSetSize == 0) {
        return requests;
    }

    std::mt19937_64 rng(seed);
    std::uniform_int_distribution<std::size_t> dist(0, hotSetSize - 1);

    for (std::size_t i = 0; i < requestCount; ++i) {
        std::string key = "KEY_" + std::to_string(dist(rng));

        requests.push_back({Request::Op::GET, key, ""});
    }

    return requests;
}

std::vector<Request> WorkloadGenerator::sequentialScan(
    std::size_t requestCount
) {
    std::vector<Request> requests;

    for (std::size_t i = 0; i < requestCount; ++i) {
        std::string key = "KEY_" + std::to_string(i);

        requests.push_back({Request::Op::GET, key, ""});
    }

    return requests;
}

std::vector<Request> WorkloadGenerator::changingHotSet(
    std::size_t requestCount,
    std::size_t hotSetSize,
    std::size_t changeInterval,
    std::uint64_t seed
) {
    std::vector<Request> requests;

    if (hotSetSize == 0) {
        return requests;
    }

    if (changeInterval == 0) {
        throw std::invalid_argument("changeInterval must be greater than zero");
    }

    std::mt19937_64 rng(seed);
    std::uniform_int_distribution<std::size_t> dist(0, hotSetSize - 1);

    for (std::size_t i = 0; i < requestCount; ++i) {
        std::size_t epoch = i / changeInterval;
        std::size_t keyIndex = epoch * hotSetSize + dist(rng);

        std::string key = "KEY_" + std::to_string(keyIndex);

        requests.push_back({Request::Op::GET, key, ""});
    }

    return requests;
}












std::vector<Request> WorkloadGenerator::repeatedHotSetWithWrites(
    std::size_t requestCount,
    std::size_t hotSetSize,
    std::size_t writeInterval,
    std::uint64_t seed
) {
    if (hotSetSize == 0 || writeInterval == 0) {
        throw std::invalid_argument(
            "hotSetSize and writeInterval must be greater than zero"
        );
    }

    std::vector<Request> requests;

    for (std::size_t i = 0; i < hotSetSize; ++i) {
        std::string key = "KEY_" + std::to_string(i);
        requests.push_back({Request::Op::PUT, key, "VALUE"});
    }

    std::mt19937_64 rng(seed);
    std::uniform_int_distribution<std::size_t> dist(0, hotSetSize - 1);

    for (std::size_t i = 0; i < requestCount; ++i) {
        if (i % writeInterval == 0) {
            std::string key = "KEY_" + std::to_string(dist(rng));
            requests.push_back({Request::Op::PUT, key, "UPDATED"});
        } else {
            std::string key = "KEY_" + std::to_string(dist(rng));
            requests.push_back({Request::Op::GET, key, ""});
        }
    }

    return requests;
}






std::vector<Request> WorkloadGenerator::sequentialScanWithWrites(
    std::size_t requestCount,
    std::size_t writeInterval
) {
    if (writeInterval == 0) {
        throw std::invalid_argument("writeInterval must be greater than zero");
    }

    std::vector<Request> requests;

    for (std::size_t i = 0; i < requestCount; ++i) {
        std::string key = "STREAM_" + std::to_string(i);

        requests.push_back({
            Request::Op::PUT,
            key,
            "VALUE"
        });

        if (i % writeInterval == 0) {
            std::string oldKey =
                "STREAM_" + std::to_string(i / 2);

            requests.push_back({
                Request::Op::GET,
                oldKey,
                ""
            });
        }
    }

    return requests;
}




std::vector<Request> WorkloadGenerator::changingHotSetWithWrites(
    std::size_t requestCount,
    std::size_t hotSetSize,
    std::size_t changeInterval,
    std::size_t writeInterval,
    std::uint64_t seed
) {
    if (hotSetSize == 0 || changeInterval == 0 || writeInterval == 0) {
        throw std::invalid_argument(
            "hotSetSize, changeInterval and writeInterval must be greater than zero"
        );
    }

    std::vector<Request> requests;
    std::mt19937_64 rng(seed);
    std::uniform_int_distribution<std::size_t> dist(0, hotSetSize - 1);

    
    for (std::size_t j = 0; j < hotSetSize; ++j) {
        std::string key = "KEY_" + std::to_string(j);
        requests.push_back({Request::Op::PUT, key, "VALUE"});
    }

    std::size_t currentEpoch = 0;

    for (std::size_t i = 0; i < requestCount; ++i) {
        std::size_t epoch = i / changeInterval;

        if (epoch != currentEpoch) {
            currentEpoch = epoch;

            for (std::size_t j = 0; j < hotSetSize; ++j) {
                std::string key = "KEY_" +
                    std::to_string(epoch * hotSetSize + j);

                requests.push_back({Request::Op::PUT, key, "VALUE"});
            }
        }

        std::size_t keyIndex = epoch * hotSetSize + dist(rng);
        std::string key = "KEY_" + std::to_string(keyIndex);

        if (i % writeInterval == 0) {
            requests.push_back({Request::Op::PUT, key, "UPDATED"});
        } else {
            requests.push_back({Request::Op::GET, key, ""});
        }
    }

    return requests;
}


}