#include "helpers/check.hpp"
#include "helpers/cli.hpp"

#include "cham/workload/request.hpp"
#include "cham/workload/workload_io.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

using cham::test::rowOf;
using cham::test::run;
using cham::workload::Request;

namespace {

// A skewed ("Zipf") workload: key number r (r = 1, 2, ...) is chosen with a probability
// proportional to 1 / r, so a few keys get most of the requests. 80% of the requests are
// GET and 20% are PUT. The project has no Zipf generator, so the test makes its own;
// std::mt19937_64 is fixed by the standard, and the inverse-CDF draw below does not use
// std::*_distribution (their results differ between standard libraries).
std::vector<Request> zipfWorkload(std::size_t requests, std::size_t keys, std::uint64_t seed) {
    std::vector<double> cumulative(keys);
    double total = 0.0;

    for (std::size_t i = 0; i < keys; ++i) {
        total += 1.0 / static_cast<double>(i + 1);
        cumulative[i] = total;
    }

    std::mt19937_64 random(seed);
    const double unit = 1.0 / 9007199254740992.0; // 2^-53

    std::vector<Request> result;
    result.reserve(requests);

    for (std::size_t n = 0; n < requests; ++n) {
        const double draw = static_cast<double>(random() >> 11) * unit * total;
        const auto it = std::lower_bound(cumulative.begin(), cumulative.end(), draw);
        const std::size_t rank = static_cast<std::size_t>(it - cumulative.begin());
        const std::string key = "z_" + std::to_string(rank);

        if (random() % 100 < 20)
            result.push_back({Request::Op::PUT, key, "v"});
        else
            result.push_back({Request::Op::GET, key, ""});
    }

    return result;
}

} // namespace

// On a skewed workload LFU keeps the popular keys, so it has to beat FIFO and LRU, and the
// ADAPTIVE row (which only chooses between FIFO and LRU) cannot beat LFU.
int main() {
    const std::string filename = "zipf_test_workload.txt";
    cham::workload::WorkloadIO::save(filename, zipfWorkload(6000, 200, 2026));

    cham::cli::CommandHandler handler;
    run(handler, "CREATE 20 FIFO");

    const auto table = run(handler, "COMPARE " + filename);

    const auto fifo = rowOf(table, "FIFO");
    const auto lru = rowOf(table, "LRU");
    const auto lfu = rowOf(table, "LFU");
    const auto adaptive = rowOf(table, "ADAPTIVE");

    CHECK(fifo.size() == 6);
    CHECK(lru.size() == 6);
    CHECK(lfu.size() == 6);
    CHECK(adaptive.size() == 6);

    const auto hits = [](const std::vector<std::string>& row) { return std::stoull(row[1]); };

    CHECK(hits(lfu) > hits(fifo));
    CHECK(hits(lfu) > hits(lru));
    CHECK(hits(lfu) > hits(adaptive));

    // Every policy saw the same GETs, so hits + misses is the same in all rows.
    const auto gets = [](const std::vector<std::string>& row) {
        return std::stoull(row[1]) + std::stoull(row[2]);
    };

    CHECK_EQ(gets(fifo), gets(lru));
    CHECK_EQ(gets(fifo), gets(lfu));
    CHECK_EQ(gets(fifo), gets(adaptive));

    // REPLAY of the same file on an LFU cache gives the numbers of the LFU row.
    run(handler, "CREATE 20 LFU");
    const auto replay = run(handler, "REPLAY " + filename);
    CHECK(cham::test::has(replay, "Hits: " + lfu[1] + "\n"));
    CHECK(cham::test::has(replay, "Misses: " + lfu[2] + "\n"));
    CHECK(cham::test::has(replay, "Evictions: " + lfu[3] + "\n"));

    std::remove(filename.c_str());

    return 0;
}
