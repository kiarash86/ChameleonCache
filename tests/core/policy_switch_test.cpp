#include "cham/core/cache_factory.hpp"
#include "helpers/check.hpp"

using namespace cham::core;

static std::string keys(const ICache& c) {  // snapshot order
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

static LfuCache& asLfu(const std::unique_ptr<ICache>& c) { return static_cast<LfuCache&>(*c); }

static void listPoliciesToLfu() {
    auto fifo = CacheFactory::create(PolicyType::FIFO, 3);
    (void)fifo->put("A", "1"); (void)fifo->put("B", "2"); (void)fifo->put("C", "3");
    (void)fifo->get("A"); (void)fifo->get("Z");
    auto lfu = CacheFactory::convert(*fifo, PolicyType::LFU);
    CHECK(lfu->policy() == PolicyType::LFU && lfu->capacity() == 3);
    CHECK(keys(*lfu) == "CBA");                              // order preserved
    CHECK(asLfu(lfu).frequencyOf("A").value() == 1);          // frequencies start at 1
    CHECK(asLfu(lfu).frequencyOf("C").value() == 1);
    CHECK(lfu->stats().hits == 1 && lfu->stats().misses == 1);
    CHECK(lfu->put("D", "4").evictedKey.value() == "A");      // last in order = LRU of freq 1
    CHECK(asLfu(lfu).checkInvariants());

    auto lru = CacheFactory::create(PolicyType::LRU, 3);
    (void)lru->put("A", "1"); (void)lru->put("B", "2"); (void)lru->put("C", "3");
    (void)lru->get("A");                                      // LRU order: A C B
    auto fromLru = CacheFactory::convert(*lru, PolicyType::LFU);
    CHECK(keys(*fromLru) == "ACB");
    CHECK(fromLru->put("D", "4").evictedKey.value() == "B");
}

static void lfuToOtherPolicies() {
    LfuCache lfu(3);
    (void)lfu.put("A", "1"); (void)lfu.put("B", "2"); (void)lfu.put("C", "3");
    for (int i = 0; i < 2; ++i) (void)lfu.get("A");           // A:3
    (void)lfu.get("B");                                       // B:2, C:1
    (void)lfu.get("nope");
    CHECK(keys(lfu) == "ABC");                                // hottest first, victim last

    auto lru = CacheFactory::convert(lfu, PolicyType::LRU);
    CHECK(lru->policy() == PolicyType::LRU && keys(*lru) == "ABC");
    CHECK(lru->stats().hits == 3 && lru->stats().misses == 1 && lru->stats().evictions == 0);
    CHECK(lru->put("D", "4").evictedKey.value() == "C");      // the LFU victim is the LRU victim

    auto fifo = CacheFactory::convert(lfu, PolicyType::FIFO);
    CHECK(fifo->policy() == PolicyType::FIFO && keys(*fifo) == "ABC");
    CHECK(fifo->put("D", "4").evictedKey.value() == "C");
    CHECK(keys(lfu) == "ABC");                                // source untouched
}

static void lfuToLfuKeepsFrequencies() {
    LfuCache lfu(4);
    for (const char* k : {"A", "B", "C", "D"}) (void)lfu.put(k, std::string("v") + k);
    for (int i = 0; i < 3; ++i) (void)lfu.get("B");           // B:4
    (void)lfu.get("C");                                       // C:2
    (void)lfu.get("missing");
    auto copy = CacheFactory::convert(lfu, PolicyType::LFU);
    CHECK(keys(*copy) == keys(lfu) && keys(*copy) == "BCDA");
    CHECK(asLfu(copy).frequencyOf("B").value() == 4 && asLfu(copy).frequencyOf("C").value() == 2);
    CHECK(asLfu(copy).frequencyOf("D").value() == 1 && asLfu(copy).frequencyOf("A").value() == 1);
    CHECK(copy->stats().hits == 4 && copy->stats().misses == 1);
    CHECK(asLfu(copy).checkInvariants());
    CHECK(copy->put("E", "5").evictedKey.value() == "A");     // same next victim as the source
    CHECK(lfu.put("E", "5").evictedKey.value() == "A");
}

static void lfuRestoreRejectsBadInputAndChangesNothing() {
    LfuCache c(2);
    (void)c.put("A", "1"); (void)c.get("A");
    CHECK_THROWS(c.restoreWithFrequencies({{"X", "1", 1}, {"Y", "2", 1}, {"Z", "3", 1}}, {}),
                 std::invalid_argument);                      // over capacity
    CHECK_THROWS(c.restoreWithFrequencies({{"X", "1", 1}, {"X", "2", 2}}, {}),
                 std::invalid_argument);                      // duplicate key
    CHECK_THROWS(c.restoreWithFrequencies({{"X", "1", 0}}, {}), std::invalid_argument);  // frequency 0
    CHECK(c.size() == 1 && c.frequencyOf("A").value() == 2 && c.stats().hits == 1);
    CHECK(c.checkInvariants());
}

int main() {
    listPoliciesToLfu();
    lfuToOtherPolicies();
    lfuToLfuKeepsFrequencies();
    lfuRestoreRejectsBadInputAndChangesNothing();
    fifoToLru();
    lruToFifo();
    emptyAndSamePolicy();
    invalidTargetsAndRestore();
    return 0;
}
