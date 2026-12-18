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

    // HOT SET, SCAN, HOT SET: three parts, scan keys are used once.
    {
        const auto v = WorkloadGenerator::hotSetScanHotSet(300, 4, 42);
        const auto again = WorkloadGenerator::hotSetScanHotSet(300, 4, 42);
        const auto other = WorkloadGenerator::hotSetScanHotSet(300, 4, 43);

        CHECK(v.size() == 300);

        bool same = true;
        bool different = false;
        for (std::size_t i = 0; i < v.size(); ++i) {
            if (v[i].key != again[i].key || v[i].op != again[i].op) same = false;
            if (v[i].key != other[i].key) different = true;
            CHECK(v[i].op == Request::Op::GET);
        }
        CHECK(same);
        CHECK(different);

        for (std::size_t i = 0; i < 300; ++i) {
            const bool scanKey = v[i].key.rfind("scan_", 0) == 0;
            const bool hotKey = v[i].key.rfind("hot_", 0) == 0;
            if (i >= 100 && i < 200) {
                CHECK(scanKey);
                CHECK(v[i].key == "scan_" + std::to_string(i - 100));
            } else {
                CHECK(hotKey);
            }
        }

        // A length that 3 does not divide: the last part takes the rest.
        const auto uneven = WorkloadGenerator::hotSetScanHotSet(10, 2, 1);
        CHECK(uneven.size() == 10);
        CHECK(uneven[2].key.rfind("hot_", 0) == 0);
        CHECK(uneven[3].key == "scan_0");
        CHECK(uneven[5].key == "scan_2");
        CHECK(uneven[6].key.rfind("hot_", 0) == 0);

        // With writes
        const auto w = WorkloadGenerator::hotSetScanHotSetWithWrites(300, 4, 42, 30);
        bool anyPut = false;
        for (const auto& r : w) if (r.op == Request::Op::PUT) anyPut = true;
        CHECK(w.size() == 300);
        CHECK(anyPut);

        CHECK_THROWS(
            WorkloadGenerator::hotSetScanHotSet(10, 0, 42),
            std::invalid_argument
        );
        CHECK_THROWS(
            WorkloadGenerator::hotSetScanHotSetWithWrites(10, 4, 42, 101),
            std::invalid_argument
        );
    }

    return 0;
}
