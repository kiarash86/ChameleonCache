// Differential test: LfuCache against a naive O(n) reference model over random operation
// sequences (fixed seeds), checking contents, order, frequencies, statistics and invariants
// after every operation.
#include "cham/core/cache_factory.hpp"
#include "helpers/check.hpp"
#include "helpers/strings.hpp"
#include <algorithm>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

using namespace cham::core;

namespace {
struct Item { std::string key, value; std::uint64_t freq; std::uint64_t lastUse; };

struct LfuModel {
    std::size_t capacity;
    std::vector<Item> items;
    std::uint64_t tick = 0, hits = 0, misses = 0, evictions = 0;

    std::vector<Item>::iterator find(const std::string& k) {
        return std::find_if(items.begin(), items.end(), [&](const Item& i) { return i.key == k; });
    }
    std::optional<std::string> get(const std::string& k) {
        auto it = find(k);
        if (it == items.end()) { ++misses; return std::nullopt; }
        ++hits;
        ++it->freq;
        it->lastUse = ++tick;
        return it->value;
    }
    PutResult put(const std::string& k, const std::string& v) {
        auto it = find(k);
        if (it != items.end()) {
            it->value = v;
            it->lastUse = ++tick;
            return {false, std::nullopt};
        }
        PutResult r{true, std::nullopt};
        if (items.size() == capacity) {
            auto victim = std::min_element(
                items.begin(), items.end(), [](const Item& a, const Item& b) {
                    return a.freq != b.freq ? a.freq < b.freq : a.lastUse < b.lastUse;
                });
            r.evictedKey = victim->key;
            items.erase(victim);
            ++evictions;
        }
        items.push_back({k, v, 1, ++tick});
        return r;
    }
    bool remove(const std::string& k) {
        auto it = find(k);
        if (it == items.end()) return false;
        items.erase(it);
        return true;
    }
    // hottest first; within equal frequency most recent first (same as LfuCache::snapshot)
    std::vector<Item> ordered() const {
        auto copy = items;
        std::sort(copy.begin(), copy.end(), [](const Item& a, const Item& b) {
            return a.freq != b.freq ? a.freq > b.freq : a.lastUse > b.lastUse;
        });
        return copy;
    }
};

void compare(const LfuCache& real, const LfuModel& m) {
    CHECK(real.size() == m.items.size());
    const auto expected = m.ordered();
    const auto snap = real.frequencySnapshot();
    CHECK(snap.size() == expected.size());
    for (std::size_t i = 0; i < snap.size(); ++i) {
        CHECK(snap[i].key == expected[i].key && snap[i].value == expected[i].value);
        CHECK(snap[i].frequency == expected[i].freq);
        CHECK(real.frequencyOf(snap[i].key).value() == expected[i].freq);
    }
    CHECK(real.stats().hits == m.hits && real.stats().misses == m.misses);
    CHECK(real.stats().evictions == m.evictions);
    CHECK(real.checkInvariants());
}

void runOne(std::size_t capacity, std::uint32_t seed, int ops, std::size_t keySpace) {
    std::unique_ptr<ICache> holder = CacheFactory::create(PolicyType::LFU, capacity);
    LfuModel model{capacity, {}};
    std::mt19937 rng(seed);
    for (int i = 0; i < ops; ++i) {
        auto& cache = static_cast<LfuCache&>(*holder);
        const std::string key = cham::test::keyOf(rng() % keySpace);
        const std::string val = cham::test::valueOf(rng());
        switch (rng() % 10) {
            case 0: case 1: case 2: case 3: case 4:  // GET (frequent, to build up frequencies)
                CHECK(cache.get(key) == model.get(key));
                break;
            case 5: case 6: case 7: {  // PUT
                const auto a = cache.put(key, val);
                const auto b = model.put(key, val);
                CHECK(a.inserted == b.inserted && a.evictedKey == b.evictedKey);
                break;
            }
            case 8:  // REMOVE
                CHECK(cache.remove(key) == model.remove(key));
                break;
            default:  // rare CLEAR, or LFU -> LFU conversion which must change nothing
                if (rng() % 2 == 0) { cache.clear(); model = LfuModel{capacity, {}}; }
                else holder = CacheFactory::convert(cache, PolicyType::LFU);
                break;
        }
        compare(static_cast<LfuCache&>(*holder), model);
    }
}
} // namespace

int main() {
    for (std::size_t cap : {1u, 2u, 3u, 5u, 8u})
        for (std::uint32_t seed = 1; seed <= 30; ++seed)
            runOne(cap, seed * 7919u + static_cast<std::uint32_t>(cap), 500, 10);

    // longer runs with a larger key space: many evictions, reuse of nodes and index entries
    for (std::uint32_t seed = 1; seed <= 4; ++seed) runOne(32, seed * 104729u, 20000, 80);
    return 0;
}
