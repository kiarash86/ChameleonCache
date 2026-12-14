#include "cham/workload/replayer.hpp"
#include "cham/core/fifo_cache.hpp"
#include "helpers/check.hpp"

using namespace cham::core;
using namespace cham::workload;

static void runRequests() {
    FifoCache c(2);

    std::vector<Request> requests = {
        {Request::Op::PUT, "A", "100"},
        {Request::Op::GET, "A", ""},
        {Request::Op::GET, "B", ""},
        {Request::Op::PUT, "B", "200"},
        {Request::Op::GET, "B", ""},
        {Request::Op::GET, "X", ""}
    };

    RunResult result = Replayer::run(c, requests);

    CHECK(result.totalRequests == 4);
    CHECK(result.hits == 2);
    CHECK(result.misses == 2);
    CHECK(result.evictions == 0);
    CHECK(result.hitRate.has_value());
    CHECK(*result.hitRate == 0.5);
    CHECK(*result.missRate == 0.5);
}

int main() {
    runRequests();
    return 0;
}