#include "cham/core/fifo_cache.hpp"
#include "helpers/check.hpp"

using namespace cham::core;

static std::string order(const FifoCache& c) {  // oldest -> newest
    std::string s;
    const auto snap = c.snapshot();
    for (auto it = snap.rbegin(); it != snap.rend(); ++it) s += it->key;
    return s;
}

// Spec example: capacity 3, put A,B,C, get A, put D  ->  A is evicted, B,C,D remain.
static void specExample() {
    FifoCache c(3);
    (void)c.put("A", "1"); (void)c.put("B", "2"); (void)c.put("C", "3");
    CHECK(c.get("A").value() == "1");
    const auto r = c.put("D", "4");
    CHECK(r.inserted && r.evictedKey.value() == "A");
    CHECK(order(c) == "BCD");
    CHECK(c.stats().evictions == 1);
    CHECK(c.checkInvariants());
}

static void getDoesNotChangeOrder() {
    FifoCache c(3);
    (void)c.put("A", "1"); (void)c.put("B", "2"); (void)c.put("C", "3");
    (void)c.get("A"); (void)c.get("A"); (void)c.get("B");
    CHECK(order(c) == "ABC");
}

static void updateKeepsPositionAndNoEviction() {
    FifoCache c(3);
    (void)c.put("A", "1"); (void)c.put("B", "2"); (void)c.put("C", "3");
    const auto r = c.put("A", "new");
    CHECK(!r.inserted && !r.evictedKey.has_value());
    CHECK(c.size() == 3 && c.stats().evictions == 0);
    CHECK(c.get("A").value() == "new");
    CHECK(order(c) == "ABC");  // A is still the oldest
    const auto r2 = c.put("D", "4");
    CHECK(r2.evictedKey.value() == "A");
}

static void missCountsAndHitRate() {
    FifoCache c(2);
    CHECK(!c.stats().hitRate().has_value());  // N/A before any GET
    CHECK(!c.get("nope"));
    CHECK(c.stats().misses == 1 && c.stats().hits == 0);
    CHECK(c.stats().hitRate().value() == 0.0);
    (void)c.put("A", "1");
    CHECK(c.get("A").has_value());
    CHECK(c.stats().hitRate().value() == 0.5);
}

static void removeFromAnywhere() {
    FifoCache c(4);
    for (const char* k : {"A", "B", "C", "D"}) (void)c.put(k, "v");
    CHECK(c.remove("B"));                      // middle
    CHECK(c.remove("A"));                      // oldest (tail)
    CHECK(c.remove("D"));                      // newest (head)
    CHECK(!c.remove("missing"));
    CHECK(order(c) == "C" && c.size() == 1 && c.checkInvariants());
    CHECK(c.stats().evictions == 0);           // manual remove is not an eviction
    CHECK(!c.get("B"));
    (void)c.put("B", "again");                 // re-insert goes to the newest end
    CHECK(order(c) == "CB");
}

static void capacityOne() {
    FifoCache c(1);
    (void)c.put("x", "1");
    CHECK(c.get("x").has_value());
    CHECK(c.put("y", "2").evictedKey.value() == "x");
    CHECK(!c.get("x") && c.get("y").value() == "2");
    CHECK(c.size() == 1 && c.checkInvariants());
}

static void clearResetsEverything() {
    FifoCache c(2);
    (void)c.put("A", "1"); (void)c.put("B", "2"); (void)c.put("C", "3");
    (void)c.get("C"); (void)c.get("zzz");
    c.clear();
    CHECK(c.empty() && c.size() == 0 && c.capacity() == 2);
    CHECK(c.stats().hits == 0 && c.stats().misses == 0 && c.stats().evictions == 0);
    CHECK(c.snapshot().empty() && c.checkInvariants());
    (void)c.put("A", "1");
    CHECK(c.size() == 1);
}

static void invalidCapacity() {
    CHECK_THROWS(FifoCache(0), std::invalid_argument);
}

int main() {
    specExample();
    getDoesNotChangeOrder();
    updateKeepsPositionAndNoEviction();
    missCountsAndHitRate();
    removeFromAnywhere();
    capacityOne();
    clearResetsEverything();
    invalidCapacity();
    return 0;
}
