#include "cham/core/lfu_cache.hpp"
#include "helpers/check.hpp"
#include <limits>

using namespace cham::core;

static std::string keys(const LfuCache& c) {  // hottest first ... next victim last
    std::string s;
    for (const auto& e : c.snapshot()) s += e.key;
    return s;
}

// Spec example: capacity 3, put A,B,C, get A, put D -> B is evicted; A,C,D remain.
static void specExample() {
    LfuCache c(3);
    (void)c.put("A", "1"); (void)c.put("B", "2"); (void)c.put("C", "3");
    CHECK(c.get("A").value() == "1");
    const auto r = c.put("D", "4");
    CHECK(r.inserted && r.evictedKey.value() == "B");
    CHECK(keys(c) == "ADC");
    CHECK(c.frequencyOf("A").value() == 2);
    CHECK(c.frequencyOf("C").value() == 1 && c.frequencyOf("D").value() == 1);
    CHECK(!c.frequencyOf("B").has_value());
    CHECK(c.stats().evictions == 1 && c.size() == 3 && c.checkInvariants());
}

static void frequencyStartsAtOneAndCountsGets() {
    LfuCache c(2);
    (void)c.put("A", "1");
    CHECK(c.frequencyOf("A").value() == 1);
    for (int i = 0; i < 1000; ++i) CHECK(c.get("A").has_value());
    CHECK(c.frequencyOf("A").value() == 1001);
    CHECK(c.stats().hits == 1000 && c.checkInvariants());
}

static void missDoesNotCreateOrChangeAnything() {
    LfuCache c(2);
    CHECK(!c.stats().hitRate().has_value());               // N/A before any GET
    (void)c.put("A", "1");
    CHECK(!c.get("Z").has_value());
    CHECK(!c.frequencyOf("Z").has_value() && c.size() == 1);
    CHECK(c.frequencyOf("A").value() == 1);
    CHECK(c.stats().misses == 1 && c.stats().hits == 0);
    CHECK(c.stats().hitRate().value() == 0.0);
    CHECK(c.get("A").has_value());
    CHECK(c.stats().hitRate().value() == 0.5);
}

// Equal frequencies: the least recently used entry is evicted first.
static void tieBreakIsLeastRecentlyUsed() {
    {
        LfuCache c(3);
        (void)c.put("A", "1"); (void)c.put("B", "2"); (void)c.put("C", "3");
        CHECK(c.put("D", "4").evictedKey.value() == "A");   // all frequency 1, A is oldest
        CHECK(keys(c) == "DCB");
    }
    {
        LfuCache c(3);
        (void)c.put("A", "1"); (void)c.put("B", "2"); (void)c.put("C", "3");
        (void)c.get("C"); (void)c.get("B"); (void)c.get("A");  // all frequency 2; C used longest ago
        CHECK(keys(c) == "ABC");
        CHECK(c.put("D", "4").evictedKey.value() == "C");
        CHECK(keys(c) == "ABD");
    }
}

static void higherFrequencySurvives() {
    LfuCache c(3);
    (void)c.put("A", "1"); (void)c.put("B", "2"); (void)c.put("C", "3");
    (void)c.get("A"); (void)c.get("A"); (void)c.get("A");  // A: 4
    (void)c.get("B");                                      // B: 2, C: 1
    CHECK(c.put("D", "4").evictedKey.value() == "C");
    CHECK(c.put("E", "5").evictedKey.value() == "D");      // D (freq 1) goes before B (freq 2)
    CHECK(c.put("F", "6").evictedKey.value() == "E");
    CHECK(keys(c) == "ABF" && c.frequencyOf("A").value() == 4 && c.frequencyOf("B").value() == 2);
    CHECK(c.stats().evictions == 3 && c.checkInvariants());
}

// PUT on an existing key: value changes, frequency does not, recency is refreshed.
static void updateKeepsFrequencyRefreshesRecency() {
    LfuCache c(2);
    (void)c.put("A", "1"); (void)c.put("B", "2");           // both frequency 1, A is older
    const auto r = c.put("A", "new");
    CHECK(!r.inserted && !r.evictedKey.has_value());
    CHECK(c.size() == 2 && c.stats().evictions == 0);
    CHECK(c.frequencyOf("A").value() == 1);
    CHECK(c.put("C", "3").evictedKey.value() == "B");       // A was refreshed, so B is older
    CHECK(c.get("A").value() == "new");
    CHECK(c.checkInvariants());
}

// A freshly inserted entry is never its own victim.
static void newEntryNeverEvictsItself() {
    LfuCache c(1);
    (void)c.put("x", "1");
    for (int i = 0; i < 5; ++i) (void)c.get("x");
    CHECK(c.frequencyOf("x").value() == 6);
    const auto r = c.put("y", "2");
    CHECK(r.inserted && r.evictedKey.value() == "x");
    CHECK(c.frequencyOf("y").value() == 1 && !c.frequencyOf("x").has_value());
    CHECK(c.get("y").value() == "2" && c.size() == 1 && c.checkInvariants());
}

static void removeDropsFrequencyAndIsNotAnEviction() {
    LfuCache c(3);
    (void)c.put("A", "1"); (void)c.put("B", "2"); (void)c.put("C", "3");
    (void)c.get("B"); (void)c.get("C");                    // A:1 B:2 C:2
    CHECK(c.remove("A") && !c.remove("A"));                // removes the whole minimum bucket
    CHECK(c.size() == 2 && c.stats().evictions == 0 && c.checkInvariants());
    CHECK(!c.put("D", "4").evictedKey.has_value());        // free slot, nothing evicted
    CHECK(c.put("E", "5").evictedKey.value() == "D");      // D (freq 1) is the lowest now
    CHECK(c.remove("B"));
    (void)c.put("B", "again");
    CHECK(c.frequencyOf("B").value() == 1);                // a re-added key starts over
    CHECK(c.checkInvariants());
}

static void removeFromMiddleOfBucketAndHighest() {
    LfuCache c(4);
    for (const char* k : {"A", "B", "C", "D"}) (void)c.put(k, "v");
    (void)c.get("D"); (void)c.get("D");                    // D:3, others 1; bucket1 = C B A
    CHECK(c.remove("B"));                                  // middle of a bucket
    CHECK(c.remove("D"));                                  // the only entry of the top bucket
    CHECK(keys(c) == "CA" && c.checkInvariants());
    // C and A remain (capacity 4): two free slots, then the next insert evicts the oldest
    CHECK(!c.put("E", "5").evictedKey.has_value());
    CHECK(!c.put("F", "6").evictedKey.has_value() && c.size() == 4);
    CHECK(c.put("G", "7").evictedKey.value() == "A");      // A: freq 1 and oldest of bucket 1
    CHECK(c.checkInvariants());
}

static void snapshotOrderAndFrequencies() {
    LfuCache c(4);
    for (const char* k : {"A", "B", "C", "D"}) (void)c.put(k, std::string("v") + k);
    (void)c.get("B"); (void)c.get("B"); (void)c.get("C");  // A:1 B:3 C:2 D:1
    CHECK(keys(c) == "BCDA");
    const auto fs = c.frequencySnapshot();
    CHECK(fs.size() == 4);
    CHECK(fs[0].key == "B" && fs[0].frequency == 3 && fs[0].value == "vB");
    CHECK(fs[1].key == "C" && fs[1].frequency == 2);
    CHECK(fs[2].key == "D" && fs[2].frequency == 1);
    CHECK(fs[3].key == "A" && fs[3].frequency == 1);
    CHECK(c.put("E", "5").evictedKey.value() == "A");      // the last element was the victim
}

static void clearResetsEverything() {
    LfuCache c(2);
    (void)c.put("A", "1"); (void)c.put("B", "2"); (void)c.put("C", "3");
    (void)c.get("C"); (void)c.get("zzz");
    c.clear();
    CHECK(c.empty() && c.size() == 0 && c.capacity() == 2 && c.snapshot().empty());
    CHECK(c.stats().hits == 0 && c.stats().misses == 0 && c.stats().evictions == 0);
    CHECK(!c.frequencyOf("C").has_value() && c.checkInvariants());
    (void)c.put("A", "1");
    CHECK(c.frequencyOf("A").value() == 1 && c.size() == 1);
}

// A saturated counter must neither wrap around to 0 nor break the bucket order.
static void saturatedFrequencyDoesNotWrap() {
    constexpr std::uint64_t kMax = std::numeric_limits<std::uint64_t>::max();
    LfuCache c(2);
    c.restoreWithFrequencies({{"A", "1", kMax}, {"B", "2", 1}}, {});
    CHECK(c.get("A").value() == "1");
    CHECK(c.frequencyOf("A").value() == kMax);
    CHECK(c.checkInvariants());
    CHECK(c.get("B").has_value());
    CHECK(c.frequencyOf("B").value() == 2 && c.checkInvariants());
    CHECK(c.put("C", "3").evictedKey.value() == "B");      // A (max) must never be the victim
}

static void capacityAndPolicy() {
    CHECK_THROWS(LfuCache(0), std::invalid_argument);
    LfuCache c(5);
    CHECK(c.policy() == PolicyType::LFU && c.capacity() == 5 && c.empty());
}

int main() {
    specExample();
    frequencyStartsAtOneAndCountsGets();
    missDoesNotCreateOrChangeAnything();
    tieBreakIsLeastRecentlyUsed();
    higherFrequencySurvives();
    updateKeepsFrequencyRefreshesRecency();
    newEntryNeverEvictsItself();
    removeDropsFrequencyAndIsNotAnEviction();
    removeFromMiddleOfBucketAndHighest();
    snapshotOrderAndFrequencies();
    clearResetsEverything();
    saturatedFrequencyDoesNotWrap();
    capacityAndPolicy();
    return 0;
}
