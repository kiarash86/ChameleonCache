#include "helpers/check.hpp"

#include "cham/core/fifo_cache.hpp"
#include "cham/workload/replayer.hpp"

#include <vector>

int main() {
    cham::core::FifoCache cache(2);

    std::vector<cham::workload::Request> requests = {
        {cham::workload::Request::Op::PUT, "A", "Apple"},
        {cham::workload::Request::Op::PUT, "B", "Banana"},
        {cham::workload::Request::Op::GET, "A", ""},
        {cham::workload::Request::Op::PUT, "C", "Cherry"}
    };

    cham::workload::Replayer::run(cache, requests);

    CHECK(cache.stats().hits == 1);
    CHECK(cache.stats().misses == 0);
    CHECK(cache.stats().evictions == 1);
    CHECK(cache.size() == 2);

    const auto entries = cache.snapshot();

    bool foundA = false;
    bool foundB = false;
    bool foundC = false;

    for (const auto& entry : entries) {
        if (entry.key == "A") foundA = true;
        if (entry.key == "B") foundB = true;
        if (entry.key == "C") foundC = true;
    }

    CHECK(!foundA);
    CHECK(foundB);
    CHECK(foundC);

    return 0;
}
