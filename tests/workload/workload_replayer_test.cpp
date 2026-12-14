#include "cham/workload/workload_replayer.hpp"
#include "cham/core/fifo_cache.hpp"
#include "helpers/check.hpp"

using namespace cham::core;
using namespace cham::workload;

static void putAndGet() {
    FifoCache c(3);

    Request p{Request::Op::PUT, "A", "100"};
    WorkloadReplayer::execute(p, c);

    CHECK(c.size() == 1);

    Request g{Request::Op::GET, "A", ""};
    WorkloadReplayer::execute(g, c);

    CHECK(c.stats().hits == 1);
    CHECK(c.stats().misses == 0);
}

static void getMissingKey() {
    FifoCache c(3);

    Request g{Request::Op::GET, "X", ""};
    WorkloadReplayer::execute(g, c);

    CHECK(c.stats().misses == 1);
}

static void removeKey() {
    FifoCache c(3);

    Request p{Request::Op::PUT, "A", "100"};
    WorkloadReplayer::execute(p, c);

    Request r{Request::Op::REMOVE, "A", ""};
    WorkloadReplayer::execute(r, c);

    CHECK(c.size() == 0);

    Request g{Request::Op::GET, "A", ""};
    WorkloadReplayer::execute(g, c);

    CHECK(c.stats().misses == 1);
}

int main() {
    putAndGet();
    getMissingKey();
    removeKey();

    return 0;
}