// Differential test: compare FifoCache/LruCache against a naive O(n) reference model
// over many random operation sequences. Deterministic (fixed seeds).
#include "cham/core/cache_factory.hpp"
#include "cham/core/fifo_cache.hpp"
#include "cham/core/lru_cache.hpp"
#include "helpers/check.hpp"
#include "helpers/strings.hpp"
#include <algorithm>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

using namespace cham::core;

namespace {
struct Model {
    PolicyType policy;
    std::size_t capacity;
    std::vector<Entry> items;  // oldest/LRU first -> newest/MRU last
    std::uint64_t hits = 0, misses = 0, evictions = 0;

    std::vector<Entry>::iterator find(const std::string& k) {
        return std::find_if(items.begin(), items.end(), [&](const Entry& e) { return e.key == k; });
    }
    std::optional<std::string> get(const std::string& k) {
        auto it = find(k);
        if (it == items.end()) { ++misses; return std::nullopt; }
        ++hits;
        Entry e = *it;
        if (policy == PolicyType::LRU) { items.erase(it); items.push_back(e); }
        return e.value;
    }
    PutResult put(const std::string& k, const std::string& v) {
        auto it = find(k);
        if (it != items.end()) {
            it->value = v;
            if (policy == PolicyType::LRU) { Entry e = *it; items.erase(it); items.push_back(e); }
            return {false, std::nullopt};
        }
        PutResult r{true, std::nullopt};
        if (items.size() == capacity) {
            r.evictedKey = items.front().key;
            items.erase(items.begin());
            ++evictions;
        }
        items.push_back({k, v});
        return r;
    }
    bool remove(const std::string& k) {
        auto it = find(k);
        if (it == items.end()) return false;
        items.erase(it);
        return true;
    }
};

void compare(const ICache& real, const Model& m) {
    CHECK(real.size() == m.items.size());
    const auto snap = real.snapshot();  // newest/MRU first
    CHECK(snap.size() == m.items.size());
    for (std::size_t i = 0; i < snap.size(); ++i) {
        const auto& expected = m.items[m.items.size() - 1 - i];
        CHECK(snap[i].key == expected.key && snap[i].value == expected.value);
    }
    CHECK(real.stats().hits == m.hits);
    CHECK(real.stats().misses == m.misses);
    CHECK(real.stats().evictions == m.evictions);
}

void runOne(PolicyType policy, std::size_t capacity, std::uint32_t seed, int ops,
            std::size_t keySpace) {
    auto cache = CacheFactory::create(policy, capacity);
    Model model{policy, capacity, {}};
    std::mt19937 rng(seed);
    for (int i = 0; i < ops; ++i) {
        const std::string key = cham::test::keyOf(rng() % keySpace);
        const std::string val = cham::test::valueOf(rng());
        switch (rng() % 10) {
            case 0: case 1: case 2: case 3: {  // GET
                const auto a = cache->get(key);
                const auto b = model.get(key);
                CHECK(a == b);
                break;
            }
            case 4: case 5: case 6: case 7: {  // PUT
                const auto a = cache->put(key, val);
                const auto b = model.put(key, val);
                CHECK(a.inserted == b.inserted && a.evictedKey == b.evictedKey);
                break;
            }
            case 8:  // REMOVE
                CHECK(cache->remove(key) == model.remove(key));
                break;
            default:  // rare CLEAR or policy switch (state and stats must survive a switch)
                if (rng() % 2 == 0) {
                    cache->clear(); model = Model{model.policy, capacity, {}};
                } else {
                    const PolicyType next =
                        model.policy == PolicyType::FIFO ? PolicyType::LRU : PolicyType::FIFO;
                    cache = CacheFactory::convert(*cache, next);
                    model.policy = next;
                }
                break;
        }
        compare(*cache, model);
        CHECK(cache->policy() == model.policy);
        CHECK(dynamic_cast<ListBackedCache&>(*cache).checkInvariants());
    }
}
} // namespace

int main() {
    for (const auto policy : {PolicyType::FIFO, PolicyType::LRU})
        for (std::size_t cap : {1u, 2u, 3u, 5u, 8u})
            for (std::uint32_t seed = 1; seed <= 20; ++seed)
                runOne(policy, cap, seed * 7919u + static_cast<std::uint32_t>(cap), 400, 10);

    // longer runs with a larger key space: many evictions, reuse of nodes and index entries
    for (const auto policy : {PolicyType::FIFO, PolicyType::LRU})
        for (std::uint32_t seed = 1; seed <= 4; ++seed)
            runOne(policy, 32, seed * 104729u, 20000, 80);

    // Factory behavior
    CHECK(CacheFactory::create(PolicyType::FIFO, 4)->policy() == PolicyType::FIFO);
    CHECK(CacheFactory::create(PolicyType::LRU, 4)->policy() == PolicyType::LRU);
    CHECK(CacheFactory::create(PolicyType::LRU, 4)->capacity() == 4);
    CHECK_THROWS((void)CacheFactory::create(PolicyType::FIFO, 0), std::invalid_argument);
    CHECK_THROWS((void)CacheFactory::create(PolicyType::ADAPTIVE, 4), std::invalid_argument);
    return 0;
}
