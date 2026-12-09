// Micro-benchmark for the core cache operations. Build and run:
//   g++ -std=c++17 -O2 -Iinclude scripts/bench_core.cpp -o bench_core && ./bench_core [repeats]
// Reports the best-of-`repeats` (default 5) average ns/op for each cache size n. If the
// operations are O(1), time per operation stays roughly flat as n grows (it may drift upward
// because large working sets stop fitting in the CPU caches; that is hardware, not algorithmic
// cost).
#include "cham/core/cache_factory.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace cham::core;
using Clock = std::chrono::steady_clock;

namespace {

double nsPerOp(Clock::time_point a, Clock::time_point b, std::size_t ops) {
    return std::chrono::duration<double, std::nano>(b - a).count() / static_cast<double>(ops);
}

const char* name(PolicyType p) {
    return p == PolicyType::FIFO ? "FIFO" : p == PolicyType::LRU ? "LRU" : "LFU";
}

struct Result { double get = 1e18, update = 1e18, evict = 1e18, remove = 1e18; };

Result runOnce(PolicyType policy, std::size_t n) {
    auto cache = CacheFactory::create(policy, n);
    std::vector<std::string> keys, fresh;
    keys.reserve(n); fresh.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        keys.push_back("k" + std::to_string(i));
        fresh.push_back("f" + std::to_string(i));
    }
    for (const auto& k : keys) (void)cache->put(k, "v");

    const std::size_t ops = std::max<std::size_t>(n, 200000);
    volatile std::size_t sink = 0;
    Result r;

    auto t0 = Clock::now();
    for (std::size_t i = 0; i < ops; ++i)
        sink = sink + cache->get(keys[(i * 7919) % n]).has_value();
    auto t1 = Clock::now();
    for (std::size_t i = 0; i < ops; ++i)
        sink = sink + cache->put(keys[(i * 104729) % n], "w").inserted;
    auto t2 = Clock::now();
    // cache is full and every key is new => each PUT evicts exactly one entry
    for (std::size_t i = 0; i < n; ++i) sink = sink + cache->put(fresh[i], "v").inserted;
    auto t3 = Clock::now();
    // The n fresh keys are now exactly the stored ones; the snapshot is taken outside the timed
    // region.
    std::vector<std::string> stored;
    for (const auto& e : cache->snapshot()) stored.push_back(e.key);
    auto t4 = Clock::now();
    for (const auto& k : stored) sink = sink + cache->remove(k);
    auto t5 = Clock::now();

    r.get = nsPerOp(t0, t1, ops);
    r.update = nsPerOp(t1, t2, ops);
    r.evict = nsPerOp(t2, t3, n);
    r.remove = nsPerOp(t4, t5, stored.size());
    return r;
}

// Slowest single PUT while filling an empty cache to capacity. A hash index that grows on
// demand shows up here as occasional very slow PUTs (rehashing moves every entry).
double worstFillLatencyUs(PolicyType policy, std::size_t n, int* slowPuts) {
    auto cache = CacheFactory::create(policy, n);
    std::vector<std::string> keys;
    keys.reserve(n);
    for (std::size_t i = 0; i < n; ++i) keys.push_back("k" + std::to_string(i));
    double worst = 0;
    *slowPuts = 0;
    for (const auto& k : keys) {
        const auto t0 = Clock::now();
        cache->put(k, "v");
        const double us = std::chrono::duration<double, std::micro>(Clock::now() - t0).count();
        worst = std::max(worst, us);
        if (us > 100.0) ++*slowPuts;
    }
    return worst;
}
} // namespace

int main(int argc, char** argv) {
    const int kRepeats = argc > 1 ? std::max(1, std::atoi(argv[1])) : 5;
    std::printf("%-6s %9s | %9s %9s %9s %9s   (ns/op, best of %d)\n", "policy", "n", "GET hit",
                "PUT upd", "PUT evict", "REMOVE", kRepeats);
    for (const auto policy : {PolicyType::FIFO, PolicyType::LRU, PolicyType::LFU}) {
        for (const std::size_t n : {1000u, 10000u, 100000u, 1000000u}) {
            Result best;
            for (int i = 0; i < kRepeats; ++i) {
                const Result r = runOnce(policy, n);
                best.get = std::min(best.get, r.get);
                best.update = std::min(best.update, r.update);
                best.evict = std::min(best.evict, r.evict);
                best.remove = std::min(best.remove, r.remove);
            }
            std::printf("%-6s %9zu | %9.1f %9.1f %9.1f %9.1f\n", name(policy), n,
                        best.get, best.update, best.evict, best.remove);
        }
    }

    std::printf("\nFilling an empty cache of 1,000,000 entries (worst case over all PUTs):\n");
    for (const auto policy : {PolicyType::FIFO, PolicyType::LRU, PolicyType::LFU}) {
        int slow = 0;
        const double worst = worstFillLatencyUs(policy, 1000000, &slow);
        std::printf("  %-5s slowest single PUT = %9.1f us, PUTs slower than 100 us: %d\n",
                    name(policy), worst, slow);
    }
}
