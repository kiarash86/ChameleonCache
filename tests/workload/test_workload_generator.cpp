#include "helpers/check.hpp"
#include "cham/workload/workload_generator.hpp"

#include <stdexcept>

int main() {
    using cham::workload::WorkloadGenerator;
    using cham::workload::Request;

    // HOTSET
    const auto hot = WorkloadGenerator::repeatedHotSet(100, 5, 42);
    const auto hotAgain = WorkloadGenerator::repeatedHotSet(100, 5, 42);

    CHECK(hot.size() == 100);
    CHECK(hotAgain.size() == 100);

    for (std::size_t i = 0; i < hot.size(); ++i) {
        CHECK(hot[i].op == hotAgain[i].op);
        CHECK(hot[i].key == hotAgain[i].key);
        CHECK(hot[i].value == hotAgain[i].value);
    }

    // SCAN
    const auto scan = WorkloadGenerator::sequentialScan(100, 10, 42);
    const auto scanAgain = WorkloadGenerator::sequentialScan(100, 10, 42);

    CHECK(scan.size() == 100);

    for (std::size_t i = 0; i < scan.size(); ++i) {
        CHECK(scan[i].op == scanAgain[i].op);
        CHECK(scan[i].key == scanAgain[i].key);
        CHECK(scan[i].value == scanAgain[i].value);
    }

    // CHANGING
    const auto changing =
        WorkloadGenerator::changingHotSet(100, 5, 10, 42);

    const auto changingAgain =
        WorkloadGenerator::changingHotSet(100, 5, 10, 42);

    CHECK(changing.size() == 100);

    for (std::size_t i = 0; i < changing.size(); ++i) {
        CHECK(changing[i].op == changingAgain[i].op);
        CHECK(changing[i].key == changingAgain[i].key);
        CHECK(changing[i].value == changingAgain[i].value);
    }

    // Invalid parameters
    CHECK_THROWS(
        WorkloadGenerator::repeatedHotSet(10, 0, 42),
        std::invalid_argument
    );

    CHECK_THROWS(
        WorkloadGenerator::sequentialScan(10, 0, 42),
        std::invalid_argument
    );

    CHECK_THROWS(
        WorkloadGenerator::changingHotSet(10, 5, 0, 42),
        std::invalid_argument
    );

    // HOTSET with writes
    const auto hotWrites =
        WorkloadGenerator::repeatedHotSetWithWrites(100, 5, 42, 30);

    CHECK(hotWrites.size() == 100);
    const auto hotWritesAgain =
        WorkloadGenerator::repeatedHotSetWithWrites(100, 5, 42, 30);

    for (std::size_t i = 0; i < hotWrites.size(); ++i) {
        CHECK(hotWrites[i].op == hotWritesAgain[i].op);
        CHECK(hotWrites[i].key == hotWritesAgain[i].key);
        CHECK(hotWrites[i].value == hotWritesAgain[i].value);
    }

    bool hasPut = false;
    bool hasGet = false;

    for (const auto& request : hotWrites) {
        if (request.op == Request::Op::PUT) hasPut = true;
        if (request.op == Request::Op::GET) hasGet = true;
    }

    CHECK(hasPut);
    CHECK(hasGet);

    // SCAN with writes
    const auto scanWrites =
        WorkloadGenerator::sequentialScanWithWrites(100, 10, 42, 30);

    CHECK(scanWrites.size() == 100);

    const auto scanWritesAgain =
        WorkloadGenerator::sequentialScanWithWrites(100, 10, 42, 30);

    for (std::size_t i = 0; i < scanWrites.size(); ++i) {
        CHECK(scanWrites[i].op == scanWritesAgain[i].op);
        CHECK(scanWrites[i].key == scanWritesAgain[i].key);
        CHECK(scanWrites[i].value == scanWritesAgain[i].value);
    }
    // CHANGING with writes
    const auto changingWrites =
        WorkloadGenerator::changingHotSetWithWrites(100, 5, 10, 42, 30);

    CHECK(changingWrites.size() == 100);
    const auto changingWritesAgain =
        WorkloadGenerator::changingHotSetWithWrites(100, 5, 10, 42, 30);

    for (std::size_t i = 0; i < changingWrites.size(); ++i) {
        CHECK(changingWrites[i].op == changingWritesAgain[i].op);
        CHECK(changingWrites[i].key == changingWritesAgain[i].key);
        CHECK(changingWrites[i].value == changingWritesAgain[i].value);
    }
    // Invalid write percentage
    CHECK_THROWS(
        WorkloadGenerator::repeatedHotSetWithWrites(10, 5, 42, 101),
        std::invalid_argument
    );

    return 0;
}
