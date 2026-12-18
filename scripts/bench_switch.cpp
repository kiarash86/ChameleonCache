// Cost of the adaptive policy (decision 23). Build and run (from the project folder):
//   g++ -std=c++17 -O2 -Iinclude scripts/bench_switch.cpp src/adaptive/*.cpp -o bench_switch
//   ./bench_switch [repeats]
// For every capacity n it measures, on a cache that is completely full:
//   switch : AdaptiveCache::setPolicy (FIFO -> LRU and LRU -> FIFO, the path used when an
//            evaluation decides to change the policy). It is a CacheFactory::convert, so it
//            copies every entry.
//   eval   : one PolicyEvaluator::evaluate call with a window of W=100 keys (two new shadow
//            caches with capacity n).
//   build  : constructing one empty cache of capacity n (an evaluation builds two).
//   GET    : one GET hit, for comparison.
// Times are the median and the best of `repeats` runs (default 7). Keys are short ("k123",
// they fit in the small-string buffer) or long (40 characters, every copy allocates).
#include "cham/adaptive/adaptive_cache.hpp"
#include "cham/adaptive/policy_evaluator.hpp"
#include "cham/core/cache_factory.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace cham::adaptive;
using namespace cham::core;
using Clock = std::chrono::steady_clock;

namespace {

double ms(Clock::time_point a, Clock::time_point b) {
    return std::chrono::duration<double, std::milli>(b - a).count();
}

std::string makeKey(std::size_t i, bool longKey) {
    std::string k = "k" + std::to_string(i);
    if (longKey) k += std::string(40, '#');
    return k;
}

struct Summary { double median = 0, best = 0; };

Summary summarize(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    return {v[v.size() / 2], v.front()};
}

// full cache (every key different), then `repeats` switches, alternating the direction
Summary switchCost(std::size_t n, bool longKey, int repeats) {
    AdaptiveConfig config;
    AdaptiveCache cache(n, config);   // starts as FIFO
    for (std::size_t i = 0; i < n; ++i) (void)cache.put(makeKey(i, longKey), "v");

    std::vector<double> times;
    PolicyType next = PolicyType::LRU;
    for (int r = 0; r < repeats; ++r) {
        const auto t0 = Clock::now();
        cache.setPolicy(next);
        const auto t1 = Clock::now();
        if (cache.activePolicy() != next || cache.size() != n) {
            std::fprintf(stderr, "switch did not keep the entries\n");
            std::exit(1);
        }
        times.push_back(ms(t0, t1));
        next = next == PolicyType::LRU ? PolicyType::FIFO : PolicyType::LRU;
    }
    return summarize(times);
}

// one evaluation of a window of W keys, capacity n
Summary evalCost(std::size_t n, std::size_t W, int repeats) {
    std::vector<std::string> window;
    for (std::size_t i = 0; i < W; ++i) window.push_back(makeKey(i % 10, false));
    std::vector<double> times;
    for (int r = 0; r < repeats; ++r) {
        const auto t0 = Clock::now();
        const EvaluationResult res = PolicyEvaluator::evaluate(window, n, PolicyType::FIFO);
        const auto t1 = Clock::now();
        if (res.fifo.requests() != W) {
            std::fprintf(stderr, "unexpected shadow statistics\n");
            std::exit(1);
        }
        times.push_back(ms(t0, t1));
    }
    return summarize(times);
}

// constructing one empty cache of capacity n
Summary buildCost(std::size_t n, int repeats) {
    std::vector<double> times;
    for (int r = 0; r < repeats; ++r) {
        const auto t0 = Clock::now();
        auto cache = CacheFactory::create(PolicyType::LRU, n);
        const auto t1 = Clock::now();
        if (cache->size() != 0) std::exit(1);
        times.push_back(ms(t0, t1));
    }
    return summarize(times);
}

// average time of a GET hit on a full cache, in ns
double getCostNs(std::size_t n, int repeats) {
    auto cache = CacheFactory::create(PolicyType::LRU, n);
    std::vector<std::string> keys;
    for (std::size_t i = 0; i < n; ++i) keys.push_back(makeKey(i, false));
    for (const auto& k : keys) (void)cache->put(k, "v");
    const std::size_t ops = std::max<std::size_t>(n, 200000);
    volatile std::size_t sink = 0;
    double best = 1e18;
    for (int r = 0; r < repeats; ++r) {
        const auto t0 = Clock::now();
        for (std::size_t i = 0; i < ops; ++i) sink = sink + cache->get(keys[(i * 7919) % n]).has_value();
        const auto t1 = Clock::now();
        best = std::min(best, ms(t0, t1) * 1e6 / static_cast<double>(ops));
    }
    return best;
}

} // namespace

int main(int argc, char** argv) {
    const int repeats = argc > 1 ? std::max(1, std::atoi(argv[1])) : 7;
    const std::size_t W = 100;
    const std::size_t sizes[] = {1000, 10000, 100000, 1000000, 2000000};

    std::printf("median and best of %d runs; times in ms unless written otherwise\n\n", repeats);
    std::printf("policy switch (setPolicy, full cache)\n");
    std::printf("%10s | %-10s %12s %12s %14s\n", "n", "keys", "median", "best", "ns per entry");
    for (const std::size_t n : sizes) {
        for (const bool longKey : {false, true}) {
            const Summary s = switchCost(n, longKey, repeats);
            std::printf("%10zu | %-10s %12.3f %12.3f %14.1f\n", n, longKey ? "long (40+)" : "short",
                        s.median, s.best, s.median * 1e6 / static_cast<double>(n));
        }
    }

    std::printf("\none evaluation (W=%zu keys, two new shadows of capacity n), building one empty\n", W);
    std::printf("cache of capacity n, and one GET hit\n");
    std::printf("%10s | %14s %14s %16s %14s\n", "n", "eval median", "eval best", "build 1 cache", "GET hit (ns)");
    for (const std::size_t n : sizes) {
        const Summary e = evalCost(n, W, repeats);
        const Summary b = buildCost(n, repeats);
        std::printf("%10zu | %11.4f ms %11.4f ms %13.4f ms %14.1f\n", n, e.median, e.best, b.median,
                    getCostNs(n, 3));
    }
    return 0;
}
