#include "helpers/check.hpp"
#include "cham/workload/workload_io.hpp"

#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <vector>

int main() {
    const std::string filename = "test_workload_input.txt";

    {
        std::ofstream file(filename);
        CHECK(file.is_open());

        file << "PUT A Apple\n";
        file << "PUT B Banana\n";
        file << "GET A\n";
        file << "REMOVE B\n";
    }

    const auto requests = cham::workload::WorkloadIO::load(filename);

    CHECK(requests.size() == 4);

    CHECK(requests[0].op == cham::workload::Request::Op::PUT);
    CHECK(requests[0].key == "A");
    CHECK(requests[0].value == "Apple");

    CHECK(requests[1].op == cham::workload::Request::Op::PUT);
    CHECK(requests[1].key == "B");

    CHECK(requests[2].op == cham::workload::Request::Op::GET);
    CHECK(requests[2].key == "A");

    CHECK(requests[3].op == cham::workload::Request::Op::REMOVE);
    CHECK(requests[3].key == "B");

    std::remove(filename.c_str());

    // Saving and loading must preserve whitespace and escaped characters.
    const std::string roundTripFilename = "test_workload_round_trip.txt";
    const std::vector<cham::workload::Request> original = {
        {cham::workload::Request::Op::PUT, "message", "hello world"},
        {cham::workload::Request::Op::PUT, "quoted", "say \"hello\""},
        {cham::workload::Request::Op::PUT, "path", "C:\\temp\\cache"},
        {cham::workload::Request::Op::GET, "message", ""},
        {cham::workload::Request::Op::REMOVE, "quoted", ""}
    };

    cham::workload::WorkloadIO::save(roundTripFilename, original);
    const auto restored = cham::workload::WorkloadIO::load(roundTripFilename);

    CHECK(restored.size() == original.size());
    for (std::size_t i = 0; i < original.size(); ++i) {
        CHECK(restored[i].op == original[i].op);
        CHECK(restored[i].key == original[i].key);
        CHECK(restored[i].value == original[i].value);
    }

    std::remove(roundTripFilename.c_str());

    const std::string invalidFilename = "test_workload_invalid.txt";

    {
        std::ofstream file(invalidFilename);
        CHECK(file.is_open());
        file << "UNKNOWN A\n";
    }

    CHECK_THROWS(
        cham::workload::WorkloadIO::load(invalidFilename),
        std::runtime_error
    );

    std::remove(invalidFilename.c_str());

    return 0;
}
