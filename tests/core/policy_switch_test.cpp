#include "cham/core/cache_factory.hpp"
#include "helpers/check.hpp"

using namespace cham::core;

static std::string keys(const ICache& c) {  // newest/MRU first
    std::string s;
    for (const auto& e : c.snapshot()) s += e.key;
    return s;
}

// FIFO -> LRU keeps entries, order and stats; afterwards recency matters.
static void fifoToLru() {
    auto fifo = CacheFactory::create(PolicyType::FIFO, 3);
    (void)fifo->put("A", "1"); (void)fifo->put("B", "2"); (void)fifo->put("C", "3");
    (void)fifo->get("A"); (void)fifo->get("Z");
    auto lru = CacheFactory::convert(*fifo, PolicyType::LRU);
    CHECK(lru->policy() == PolicyType::LRU && lru->capacity() == 3);
    CHECK(keys(*lru) == "CBA");
    CHECK(lru->stats().hits == 1 && lru->stats().misses == 1 && lru->stats().evictions == 0);
    CHECK(lru->get("A").value() == "1");     // LRU: A becomes MRU
    CHECK(lru->put("D", "4").evictedKey.value() == "B");
    CHECK(keys(*lru) == "DAC");
    CHECK(keys(*fifo) == "CBA");             // source is untouched
}

// LRU -> FIFO: afterwards hits no longer reorder.
static void lruToFifo() {
    auto lru = CacheFactory::create(PolicyType::LRU, 3);
    (void)lru->put("A", "1"); (void)lru->put("B", "2"); (void)lru->put("C", "3");
    (void)lru->get("A");                      // LRU order: A C B
    auto fifo = CacheFactory::convert(*lru, PolicyType::FIFO);
    CHECK(fifo->policy() == PolicyType::FIFO && keys(*fifo) == "ACB");
    CHECK(fifo->get("B").has_value());        // FIFO: no reordering
    CHECK(keys(*fifo) == "ACB");
    CHECK(fifo->put("D", "4").evictedKey.value() == "B");
}

static void emptyAndSamePolicy() {
    auto a = CacheFactory::create(PolicyType::LRU, 2);
    auto b = CacheFactory::convert(*a, PolicyType::FIFO);
    CHECK(b->empty() && b->capacity() == 2 && b->stats().hits == 0);
    auto c = CacheFactory::convert(*a, PolicyType::LRU);  // same policy is a plain copy
    CHECK(c->policy() == PolicyType::LRU && c->empty());
}

static void invalidTargetsAndRestore() {
    auto a = CacheFactory::create(PolicyType::LRU, 2);
    CHECK_THROWS((void)CacheFactory::convert(*a, PolicyType::ADAPTIVE), std::invalid_argument);

    FifoCache f(2);
    CHECK_THROWS(f.restore({{"A", "1"}, {"B", "2"}, {"C", "3"}}, {}), std::invalid_argument);
    CHECK_THROWS(f.restore({{"A", "1"}, {"A", "2"}}, {}), std::invalid_argument);
    CHECK(f.empty() && f.checkInvariants());  // failed restore leaves a valid empty cache
}

int main() {
    fifoToLru();
    lruToFifo();
    emptyAndSamePolicy();
    invalidTargetsAndRestore();
    return 0;
}
