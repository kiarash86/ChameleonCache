#include "cham/core/lru_cache.hpp"
#include "helpers/check.hpp"

using namespace cham::core;

static std::string order(const LruCache& c) {  // MRU -> LRU
    std::string s;
    for (const auto& e : c.snapshot()) s += e.key;
    return s;
}

// Spec example: capacity 3, put A,B,C, get A, put D  ->  B is evicted, A,C,D remain.
static void specExample() {
    LruCache c(3);
    (void)c.put("A", "1"); (void)c.put("B", "2"); (void)c.put("C", "3");
    CHECK(c.get("A").value() == "1");
    const auto r = c.put("D", "4");
    CHECK(r.inserted && r.evictedKey.value() == "B");
    CHECK(order(c) == "DAC");
    CHECK(c.stats().evictions == 1 && c.checkInvariants());
}

static void missDoesNotChangeOrder() {
    LruCache c(3);
    (void)c.put("A", "1"); (void)c.put("B", "2"); (void)c.put("C", "3");
    CHECK(order(c) == "CBA");
    CHECK(!c.get("Z"));
    CHECK(order(c) == "CBA");
    CHECK(c.stats().misses == 1 && c.stats().hits == 0);
}

static void putOnExistingMovesToMru() {
    LruCache c(3);
    (void)c.put("A", "1"); (void)c.put("B", "2"); (void)c.put("C", "3");
    const auto r = c.put("A", "new");
    CHECK(!r.inserted && !r.evictedKey.has_value());
    CHECK(c.size() == 3 && c.stats().evictions == 0);
    CHECK(order(c) == "ACB");
    CHECK(c.put("D", "4").evictedKey.value() == "B");
    CHECK(c.get("A").value() == "new");
}

static void hitOnMruIsStable() {
    LruCache c(2);
    (void)c.put("A", "1"); (void)c.put("B", "2");
    (void)c.get("B"); (void)c.get("B");
    CHECK(order(c) == "BA" && c.checkInvariants());
}

static void evictionOrderFollowsRecency() {
    LruCache c(3);
    (void)c.put("A", "1"); (void)c.put("B", "2"); (void)c.put("C", "3");
    (void)c.get("A");  // MRU..LRU = A C B
    (void)c.get("B");  // MRU..LRU = B A C
    CHECK(c.put("D", "4").evictedKey.value() == "C");
    CHECK(c.put("E", "5").evictedKey.value() == "A");
    CHECK(c.put("F", "6").evictedKey.value() == "B");
    CHECK(c.stats().evictions == 3);
}

static void removeAndReinsert() {
    LruCache c(3);
    (void)c.put("A", "1"); (void)c.put("B", "2"); (void)c.put("C", "3");
    CHECK(c.remove("B") && !c.remove("B"));
    CHECK(order(c) == "CA" && c.size() == 2 && c.checkInvariants());
    CHECK(c.stats().evictions == 0);
    (void)c.put("B", "x");
    CHECK(order(c) == "BCA");
    CHECK(c.put("D", "4").evictedKey.value() == "A");  // full again -> LRU (A) goes
}

static void capacityOne() {
    LruCache c(1);
    (void)c.put("x", "1");
    CHECK(c.get("x").has_value());
    CHECK(!c.get("z"));
    CHECK(c.stats().hits == 1 && c.stats().misses == 1);
    CHECK(c.put("y", "2").evictedKey.value() == "x");
    CHECK(c.size() == 1 && c.checkInvariants());
}

static void clearResetsEverything() {
    LruCache c(2);
    (void)c.put("A", "1"); (void)c.put("B", "2"); (void)c.put("C", "3");
    (void)c.get("C"); (void)c.get("zzz");
    c.clear();
    CHECK(c.empty() && c.capacity() == 2 && c.snapshot().empty());
    CHECK(c.stats().hits == 0 && c.stats().misses == 0 && c.stats().evictions == 0);
    CHECK(c.checkInvariants());
}

static void invalidCapacity() {
    CHECK_THROWS(LruCache(0), std::invalid_argument);
}

int main() {
    specExample();
    missDoesNotChangeOrder();
    putOnExistingMovesToMru();
    hitOnMruIsStable();
    evictionOrderFollowsRecency();
    removeAndReinsert();
    capacityOne();
    clearResetsEverything();
    invalidCapacity();
    return 0;
}
