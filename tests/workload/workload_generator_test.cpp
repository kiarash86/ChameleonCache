#include "cham/workload/workload_generator.hpp"
#include "helpers/check.hpp"

#include <stdexcept>
using namespace cham::workload;

static void generateRepeatedHotSet() {
    auto requests = WorkloadGenerator::repeatedHotSet(100, 3, 42);

    CHECK(requests.size() == 100);

    for (const auto& request : requests) {
        CHECK(request.op == Request::Op::GET);

        CHECK(
            request.key == "KEY_0" ||
            request.key == "KEY_1" ||
            request.key == "KEY_2"
        );
    }
}

static void sameSeedProducesSameRequests() {
    auto first = WorkloadGenerator::repeatedHotSet(100, 3, 42);
    auto second = WorkloadGenerator::repeatedHotSet(100, 3, 42);

    CHECK(first.size() == second.size());

    for (std::size_t i = 0; i < first.size(); ++i) {
        CHECK(first[i].key == second[i].key);
    }
}

static void zeroHotSet() {
    auto requests = WorkloadGenerator::repeatedHotSet(100, 0, 42);

    CHECK(requests.empty());
}


static void generateSequentialScan() {
    auto requests = WorkloadGenerator::sequentialScan(5);

    CHECK(requests.size() == 5);

    for (std::size_t i = 0; i < requests.size(); ++i) {
        CHECK(requests[i].op == Request::Op::GET);
        CHECK(requests[i].key == "KEY_" + std::to_string(i));
    }
}


static void generateChangingHotSet() {
    auto requests = WorkloadGenerator::changingHotSet(12, 3, 4, 42);

    CHECK(requests.size() == 12);

    for (std::size_t i = 0; i < 12; ++i) {
        CHECK(requests[i].op == Request::Op::GET);

        std::size_t epoch = i / 4;

        std::size_t minKey = epoch * 3;
        std::size_t maxKey = minKey + 2;

        std::string expected1 = "KEY_" + std::to_string(minKey);
        std::string expected2 = "KEY_" + std::to_string(minKey + 1);
        std::string expected3 = "KEY_" + std::to_string(maxKey);

        CHECK(
            requests[i].key == expected1 ||
            requests[i].key == expected2 ||
            requests[i].key == expected3
        );
    }
}


static void sameSeedProducesSameChangingHotSet() {
    auto first = WorkloadGenerator::changingHotSet(20, 3, 5, 42);
    auto second = WorkloadGenerator::changingHotSet(20, 3, 5, 42);

    CHECK(first.size() == second.size());

    for (std::size_t i = 0; i < first.size(); ++i) {
        CHECK(first[i].key == second[i].key);
    }
}




static void differentSeedsProduceDifferentRequests() {
    auto first = WorkloadGenerator::repeatedHotSet(100, 10, 42);
    auto second = WorkloadGenerator::repeatedHotSet(100, 10, 43);

    bool different = false;

    for (std::size_t i = 0; i < first.size(); ++i) {
        if (first[i].key != second[i].key) {
            different = true;
            break;
        }
    }

    CHECK(different);
}

static void zeroChangeIntervalThrows() {
    bool thrown = false;

    try {
        WorkloadGenerator::changingHotSet(10, 3, 0, 42);
    } catch (const std::invalid_argument&) {
        thrown = true;
    }

    CHECK(thrown);
}

static void testRepeatedHotSetWithWrites() {
    auto requests =
        WorkloadGenerator::repeatedHotSetWithWrites(100, 5, 10, 42);

    CHECK(requests.size() == 105);

    std::size_t puts = 0;
    std::size_t gets = 0;

    for (const auto& request : requests) {
        if (request.op == Request::Op::PUT) {
            puts++;
        } else if (request.op == Request::Op::GET) {
            gets++;
        }
    }

    CHECK(puts == 15);
    CHECK(gets == 90);
}

static void testSequentialScanWithWrites() {
    auto requests =
        WorkloadGenerator::sequentialScanWithWrites(100, 10);

    CHECK(requests.size() == 110);

    std::size_t puts = 0;
    std::size_t gets = 0;

    for (const auto& request : requests) {
        if (request.op == Request::Op::PUT) {
            puts++;
        } else if (request.op == Request::Op::GET) {
            gets++;
        }
    }

    CHECK(puts == 100);
    CHECK(gets == 10);
}

static void testChangingHotSetWithWrites() {
    auto requests =
        WorkloadGenerator::changingHotSetWithWrites(100, 5, 20, 10, 42);

    CHECK(requests.size() == 125);

    std::size_t puts = 0;
    std::size_t gets = 0;

    for (const auto& request : requests) {
        if (request.op == Request::Op::PUT) {
            puts++;
        } else if (request.op == Request::Op::GET) {
            gets++;
        }
    }

    CHECK(puts == 35);
    CHECK(gets == 90);
}
int main() {
    generateRepeatedHotSet();
    sameSeedProducesSameRequests();
    zeroHotSet();
    generateSequentialScan();

    generateChangingHotSet();
    sameSeedProducesSameChangingHotSet();

    differentSeedsProduceDifferentRequests();
    zeroChangeIntervalThrows();

    testRepeatedHotSetWithWrites();

    testSequentialScanWithWrites();

    testChangingHotSetWithWrites();
    return 0;
}