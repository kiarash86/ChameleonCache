#include "cham/core/cache_factory.hpp"
#include "helpers/check.hpp"

using namespace cham::core;

static std::string keys(const ICache& c) {  // snapshot order
    std::string s;
    for (const auto& e : c.snapshot()) s += e.key;
    return s;
}

static LfuCache& asLfu(const std::unique_ptr<ICache>& c) { return static_cast<LfuCache&>(*c); }

// FIFO -> LRU keeps entries, order and stats; afterwards recency matters.
static void fifoToLru() {
    auto fifo = CacheFactory::create(PolicyType::FIFO, 3);
    fifo->put("A", "1"); fifo->put("B", "2"); fifo->put("C", "3");
    fifo->get("A"); fifo->get("Z");
    auto lru = CacheFactory::convert(*fifo, PolicyType::LRU);
    CHECK(lru->policy() == PolicyType::LRU && lru->capacity() == 3);
    CHECK(keys(*lru) == "CBA");
    CHECK(lru->stats().hits == 1 && lru->stats().misses == 1 && lru->stats().evictions == 0);
    CHECK(lru->get("A").value() == "1");     // LRU: A becomes MRU
    CHECK(lru->put("D", "4").evictedKey.value() == "B");
    CHECK(keys(*lru) == "DAC");
    CHECK(keys(*fifo) == "CBA");             // the source is untouched
}

// LRU -> FIFO: afterwards hits no longer reorder.
static void lruToFifo() {
    auto lru = CacheFactory::create(PolicyType::LRU, 3);
    lru->put("A", "1"); lru->put("B", "2"); lru->put("C", "3");
    lru->get("A");                            // LRU order: A C B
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

static void listPoliciesToLfu() {
    auto fifo = CacheFactory::create(PolicyType::FIFO, 3);
    fifo->put("A", "1"); fifo->put("B", "2"); fifo->put("C", "3");
    fifo->get("A"); fifo->get("Z");
    auto lfu = CacheFactory::convert(*fifo, PolicyType::LFU);
    CHECK(lfu->policy() == PolicyType::LFU && lfu->capacity() == 3);
    CHECK(keys(*lfu) == "CBA");                              // order preserved
    CHECK(asLfu(lfu).frequencyOf("A").value() == 1);          // frequencies start at 1
    CHECK(asLfu(lfu).frequencyOf("C").value() == 1);
    CHECK(lfu->stats().hits == 1 && lfu->stats().misses == 1);
    CHECK(lfu->put("D", "4").evictedKey.value() == "A");      // last in order = LRU of freq 1
    CHECK(asLfu(lfu).checkInvariants());

    auto lru = CacheFactory::create(PolicyType::LRU, 3);
    lru->put("A", "1"); lru->put("B", "2"); lru->put("C", "3");
    lru->get("A");                                            // LRU order: A C B
    auto fromLru = CacheFactory::convert(*lru, PolicyType::LFU);
    CHECK(keys(*fromLru) == "ACB");
    CHECK(fromLru->put("D", "4").evictedKey.value() == "B");
}

static void lfuToOtherPolicies() {
    LfuCache lfu(3);
    lfu.put("A", "1"); lfu.put("B", "2"); lfu.put("C", "3");
    for (int i = 0; i < 2; ++i) lfu.get("A");                 // A:3
    lfu.get("B");                                             // B:2, C:1
    lfu.get("nope");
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
    for (const char* k : {"A", "B", "C", "D"}) lfu.put(k, std::string("v") + k);
    for (int i = 0; i < 3; ++i) lfu.get("B");                 // B:4
    lfu.get("C");                                             // C:2
    lfu.get("missing");
    auto copy = CacheFactory::convert(lfu, PolicyType::LFU);
    CHECK(keys(*copy) == keys(lfu) && keys(*copy) == "BCDA");
    CHECK(asLfu(copy).frequencyOf("B").value() == 4 && asLfu(copy).frequencyOf("C").value() == 2);
    CHECK(asLfu(copy).frequencyOf("D").value() == 1 && asLfu(copy).frequencyOf("A").value() == 1);
    CHECK(copy->stats().hits == 4 && copy->stats().misses == 1);
    CHECK(asLfu(copy).checkInvariants());
    CHECK(copy->put("E", "5").evictedKey.value() == "A");     // same next victim as the source
    CHECK(lfu.put("E", "5").evictedKey.value() == "A");
}

static void convertRejectsAdaptive() {
    auto a = CacheFactory::create(PolicyType::LRU, 2);
    CHECK_THROWS((void)CacheFactory::convert(*a, PolicyType::ADAPTIVE), std::invalid_argument);
}

// A restore that fails must leave the cache exactly as it was (for every policy).
static void failedRestoreChangesNothing() {
    for (const PolicyType p : {PolicyType::FIFO, PolicyType::LRU, PolicyType::LFU}) {
        auto c = CacheFactory::create(p, 2);
        c->put("A", "1"); c->put("B", "2");
        c->get("A"); c->get("zzz");
        const auto entries = c->snapshot();
        const CacheStats stats = c->stats();

        auto unchanged = [&] {
            const auto now = c->snapshot();
            CHECK(now.size() == entries.size());
            for (std::size_t i = 0; i < now.size(); ++i)
                CHECK(now[i].key == entries[i].key && now[i].value == entries[i].value);
            CHECK(c->stats().hits == stats.hits && c->stats().misses == stats.misses);
            CHECK(c->stats().evictions == stats.evictions);
        };
        const std::vector<Entry> tooMany{{"X", "1"}, {"Y", "2"}, {"Z", "3"}};
        const std::vector<Entry> duplicates{{"X", "1"}, {"X", "2"}};
        if (auto* list = dynamic_cast<ListBackedCache*>(c.get())) {
            CHECK_THROWS(list->restore(tooMany, CacheStats{}), std::invalid_argument);
            CHECK_THROWS(list->restore(duplicates, CacheStats{}), std::invalid_argument);
            CHECK(list->checkInvariants());
        } else {
            auto& lfu = static_cast<LfuCache&>(*c);
            CHECK_THROWS(lfu.restore(tooMany, CacheStats{}), std::invalid_argument);
            CHECK_THROWS(lfu.restore(duplicates, CacheStats{}), std::invalid_argument);
            CHECK_THROWS(lfu.restoreWithFrequencies({{"X", "1", 0}}, CacheStats{}),
                         std::invalid_argument);
            CHECK_THROWS(lfu.restoreWithFrequencies({{"X", "1", 2}, {"X", "2", 1}}, CacheStats{}),
                         std::invalid_argument);
            CHECK(lfu.checkInvariants());
        }
        unchanged();
    }
}

// assignFrom into a cache of a different capacity: bigger is fine, smaller must fail cleanly.
static void assignFromHonoursCapacity() {
    auto source = CacheFactory::create(PolicyType::LRU, 4);
    source->put("A", "1"); source->put("B", "2"); source->put("C", "3");

    LfuCache bigger(10);
    bigger.assignFrom(*source);
    CHECK(bigger.size() == 3 && bigger.capacity() == 10 && keys(bigger) == "CBA");

    FifoCache smaller(2);
    smaller.put("X", "9");
    CHECK_THROWS(smaller.assignFrom(*source), std::invalid_argument);
    CHECK(smaller.size() == 1 && keys(smaller) == "X" && smaller.checkInvariants());

    FifoCache fits(3);
    fits.assignFrom(*source);
    CHECK(keys(fits) == "CBA" && fits.checkInvariants());

    fits.assignFrom(fits);  // self-assignment is a no-op
    CHECK(keys(fits) == "CBA");
}

int main() {
    fifoToLru();
    lruToFifo();
    emptyAndSamePolicy();
    listPoliciesToLfu();
    lfuToOtherPolicies();
    lfuToLfuKeepsFrequencies();
    convertRejectsAdaptive();
    failedRestoreChangesNothing();
    assignFromHonoursCapacity();
    return 0;
}
