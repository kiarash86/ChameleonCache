#include "cham/workload/workload_io.hpp"
#include "helpers/check.hpp"

#include <fstream>

using namespace cham::workload;

static void loadRequests() {
    std::ofstream file("test_workload.txt");

    file << "PUT A 100\n";
    file << "GET A\n";
    file << "REMOVE A\n";

    file.close();

    auto requests = WorkloadIO::load("test_workload.txt");

    CHECK(requests.size() == 3);

    CHECK(requests[0].op == Request::Op::PUT);
    CHECK(requests[0].key == "A");
    CHECK(requests[0].value == "100");

    CHECK(requests[1].op == Request::Op::GET);
    CHECK(requests[1].key == "A");

    CHECK(requests[2].op == Request::Op::REMOVE);
    CHECK(requests[2].key == "A");
}

int main() {
    loadRequests();
    return 0;
}