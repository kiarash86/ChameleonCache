// Edge cases that are easy to get wrong, run for every policy.
#include "cham/core/cache_factory.hpp"
#include "helpers/check.hpp"
#include "helpers/strings.hpp"
#include <cstdint>
#include <limits>
#include <string>
#include <type_traits>

using namespace cham::core;

static_assert(!std::is_copy_constructible_v<FifoCache> && !std::is_copy_assignable_v<FifoCache>);
static_assert(!std::is_copy_constructible_v<LruCache> && !std::is_copy_assignable_v<LruCache>);
static_assert(!std::is_copy_constructible_v<LfuCache> && !std::is_copy_assignable_v<LfuCache>);

static const PolicyType kPolicies[] = {PolicyType::FIFO, PolicyType::LRU, PolicyType::LFU};

static bool valid(ICache& c) {
    if (auto* list = dynamic_cast<ListBackedCache*>(&c)) return list->checkInvariants();
    return static_cast<LfuCache&>(c).checkInvariants();
}

// Keys and values of every length around the inline-string boundary behave like any others.
static void stringLengthsAroundTheSmallStringBoundary() {
    for (const PolicyType p : kPolicies) {
        for (const std::size_t len :
             {1u, 14u, 15u, 16u, 17u, 22u, 23u, 24u, 31u, 32u, 33u, 100u, 1000u}) {
            auto c = CacheFactory::create(p, 2);
            const std::string a(len, 'a'), b(len, 'b'), d(len, 'd');
            const std::string big(len + 17, 'V'), small(len % 3, 's');

            c->put(a, std::string(len, '1'));
            c->put(b, std::string(len, '2'));
            CHECK(c->get(a).value() == std::string(len, '1'));
            CHECK(!c->put(a, big).inserted);            // update: value grows across the boundary
            CHECK(c->get(a).value() == big);
            CHECK(!c->put(a, small).inserted);          // ... and shrinks again
            CHECK(c->get(a).value() == small);

            // FIFO evicts the oldest (a); LRU and LFU keep the recently read/updated a and evict b
            const auto r = c->put(d, "3");
            CHECK(r.inserted && r.evictedKey.has_value());
            CHECK(r.evictedKey.value() == (p == PolicyType::FIFO ? a : b));
            CHECK(c->get(d).value() == "3" && valid(*c));
            CHECK(c->remove(d) && !c->get(d).has_value() && valid(*c));
        }
    }
}

static void emptyKeyAndEmptyValue() {
    for (const PolicyType p : kPolicies) {
        auto c = CacheFactory::create(p, 2);
        c->put("", "value of the empty key");
        c->put("k", "");
        CHECK(c->get("").value() == "value of the empty key");
        const auto empty = c->get("k");
        CHECK(empty.has_value() && empty->empty());     // an empty value is a hit, not a miss
        CHECK(c->stats().hits == 2 && c->stats().misses == 0);
        CHECK(c->remove("") && !c->remove("") && valid(*c));
    }
}

static void keysAreCompareByAllBytes() {
    for (const PolicyType p : kPolicies) {
        auto c = CacheFactory::create(p, 8);
        const std::string k1("a\0b", 3), k2("a\0c", 3), k3("a", 1), k4("a\0", 2);
        c->put(k1, "1"); c->put(k2, "2"); c->put(k3, "3"); c->put(k4, "4");
        CHECK(c->size() == 4);
        CHECK(c->get(k1).value() == "1" && c->get(k2).value() == "2");
        CHECK(c->get(k3).value() == "3" && c->get(k4).value() == "4");
        const char* const utf8Keys[] = {"\xd0\xba\xd0\xbb\xd1\x8e\xd1\x87", "\xe9\x8d\xb5",
                                        "\xf0\x9f\x94\x91"};
        for (const char* utf8 : utf8Keys) {
            c->put(utf8, "u");
            CHECK(c->get(utf8).value() == "u");
        }
        CHECK(valid(*c));
    }
}

// The cache copies the caller's strings: changing them later must not affect the cache.
static void callerStringsAreCopied() {
    for (const PolicyType p : kPolicies) {
        auto c = CacheFactory::create(p, 4);
        std::string key = "a key that is long enough to live on the heap";
        std::string value = "a value that is long enough to live on the heap";
        const std::string originalKey = key, originalValue = value;
        c->put(key, value);
        key[0] = 'X';
        key += " changed";
        value.assign("other");
        CHECK(c->get(originalKey).value() == originalValue);
        CHECK(!c->get(key).has_value());

        std::string same = "key == value";
        c->put(same, same);                              // key and value are the same object
        CHECK(c->get("key == value").value() == "key == value");

        auto got = c->get(originalKey);  // the returned value is an independent copy
        c->put(originalKey, "replaced");
        CHECK(got.value() == originalValue && c->get(originalKey).value() == "replaced");
        CHECK(valid(*c));
    }
}

static void hugeCapacityDoesNotAllocateUpFront() {
    for (const PolicyType p : kPolicies) {
        const std::size_t huge[] = {std::numeric_limits<std::size_t>::max(), std::size_t{1} << 40};
        for (const std::size_t capacity : huge) {
            auto c = CacheFactory::create(p, capacity);  // must not throw bad_alloc / length_error
            c->put("a", "1"); c->put("b", "2"); c->put("c", "3");
            CHECK(c->capacity() == capacity && c->size() == 3 && c->stats().evictions == 0);
            CHECK(c->get("b").value() == "2" && valid(*c));
        }
    }
}

static void checkedCapacity() {
    CHECK_THROWS((void)CacheFactory::checkedCapacity(0), std::invalid_argument);
    CHECK_THROWS((void)CacheFactory::checkedCapacity(-1), std::invalid_argument);
    constexpr long long kMin = std::numeric_limits<long long>::min();
    CHECK_THROWS((void)CacheFactory::checkedCapacity(kMin), std::invalid_argument);
    CHECK(CacheFactory::checkedCapacity(1) == 1);
    CHECK(CacheFactory::checkedCapacity(1000000) == 1000000);
    CHECK(CacheFactory::checkedCapacity(std::numeric_limits<long long>::max()) ==
          static_cast<std::size_t>(std::numeric_limits<long long>::max()));
}

static void invalidCapacityIsRejectedEverywhere() {
    CHECK_THROWS(FifoCache(0), std::invalid_argument);
    CHECK_THROWS(LruCache(0), std::invalid_argument);
    CHECK_THROWS(LfuCache(0), std::invalid_argument);
    for (const PolicyType p : kPolicies)
        CHECK_THROWS((void)CacheFactory::create(p, 0), std::invalid_argument);
    CHECK_THROWS((void)CacheFactory::create(PolicyType::ADAPTIVE, 3), std::invalid_argument);
}

static void statisticsAndRates() {
    for (const PolicyType p : kPolicies) {
        auto c = CacheFactory::create(p, 2);
        CHECK(!c->stats().hitRate().has_value() && !c->stats().missRate().has_value());  // N/A
        c->put("a", "1");
        c->put("a", "2");
        c->remove("zz");
        CHECK(!c->stats().hitRate().has_value());        // only GET counts
        c->get("a");
        c->get("nope");
        CHECK(c->stats().requests() == 2);
        CHECK(c->stats().hitRate().value() == 0.5 && c->stats().missRate().value() == 0.5);
        c->clear();
        CHECK(c->stats().requests() == 0 && !c->stats().hitRate().has_value());
        CHECK(c->empty() && c->capacity() == 2 && valid(*c));
        c->put("b", "1");                                // fully usable after clear
        CHECK(c->get("b").value() == "1");
    }
}

static void putReportsInsertionAndEviction() {
    for (const PolicyType p : kPolicies) {
        auto c = CacheFactory::create(p, 1);
        auto first = c->put("a", "1");
        CHECK(first.inserted && !first.evictedKey.has_value());
        auto update = c->put("a", "2");
        CHECK(!update.inserted && !update.evictedKey.has_value() && c->stats().evictions == 0);
        auto second = c->put("b", "3");
        CHECK(second.inserted && second.evictedKey.value() == "a" && c->stats().evictions == 1);
    }
}

// Capacity 1 and many evictions: node and index entry are reused over and over.
static void capacityOneChurn() {
    for (const PolicyType p : kPolicies) {
        auto c = CacheFactory::create(p, 1);
        for (std::size_t i = 0; i < 3000; ++i) {
            const std::string key = cham::test::keyOf(i);
            c->put(key, cham::test::valueOf(i));
            CHECK(c->size() == 1 && c->get(key).value() == cham::test::valueOf(i));
        }
        CHECK(c->stats().evictions == 2999 && valid(*c));
    }
}
int main() {
    stringLengthsAroundTheSmallStringBoundary();
    emptyKeyAndEmptyValue();
    keysAreCompareByAllBytes();
    callerStringsAreCopied();
    hugeCapacityDoesNotAllocateUpFront();
    checkedCapacity();
    invalidCapacityIsRejectedEverywhere();
    statisticsAndRates();
    putReportsInsertionAndEviction();
    capacityOneChurn();
    return 0;
}
