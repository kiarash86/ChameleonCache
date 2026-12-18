// Memory behaviour of the caches, measured by replacing the global operator new:
//   1. fault injection: for every allocation an operation performs, make exactly that
//      allocation fail (std::bad_alloc) and check that the cache is unchanged and valid and
//      that nothing leaked (all-or-nothing guarantee);
//   2. in steady state (short keys, full cache) evictions, hits and updates allocate nothing.
#include "cham/core/cache_factory.hpp"
#include "helpers/check.hpp"
#include <cstdlib>
#include <functional>
#include <iostream>
#include <memory>
#include <new>
#include <string>
#include <vector>

// The replaced operator new uses malloc and the replaced operator delete uses free, which is
// a correct pair. If GCC inlines operator delete into library code, it sees free() called on
// a pointer that came from a (std::allocator) new and warns with -Wmismatched-new-delete in
// Release builds. Keeping the replacements out of line removes that false positive without
// hiding the warning for the rest of the project.
#if defined(__GNUC__)
#define CHAM_TEST_NOINLINE __attribute__((noinline))
#else
#define CHAM_TEST_NOINLINE
#endif

namespace {
long g_countdown = -1;  // < 0: disarmed; otherwise throw bad_alloc when it reaches 0
std::size_t g_news = 0;
std::size_t g_deletes = 0;
} // namespace

CHAM_TEST_NOINLINE void* operator new(std::size_t size) {
    if (g_countdown >= 0) {
        if (g_countdown == 0) {
            g_countdown = -1;
            throw std::bad_alloc();
        }
        --g_countdown;
    }
    if (void* p = std::malloc(size == 0 ? 1 : size)) {
        ++g_news;
        return p;
    }
    throw std::bad_alloc();
}
CHAM_TEST_NOINLINE void operator delete(void* p) noexcept {
    if (p) ++g_deletes;
    std::free(p);
}
CHAM_TEST_NOINLINE void operator delete(void* p, std::size_t) noexcept { operator delete(p); }

// std::stable_sort and friends use the nothrow forms for their scratch buffers. They must
// be replaced as well, or allocation and deallocation would go through different allocators.
// A failed nothrow allocation returns nullptr (the standard algorithms then fall back to a
// slower in-place method), so this path is exercised by the fault injection too.
CHAM_TEST_NOINLINE void* operator new(std::size_t size, const std::nothrow_t&) noexcept {
    if (g_countdown >= 0) {
        if (g_countdown == 0) {
            g_countdown = -1;
            return nullptr;
        }
        --g_countdown;
    }
    void* p = std::malloc(size == 0 ? 1 : size);
    if (p) ++g_news;
    return p;
}
CHAM_TEST_NOINLINE void operator delete(void* p, const std::nothrow_t&) noexcept { operator delete(p); }

using namespace cham::core;
using CachePtr = std::unique_ptr<ICache>;

namespace {

// A string that never fits the small-string buffer, so every copy of it allocates.
std::string longStr(const std::string& s) { return s + std::string(40, '#'); }

bool valid(ICache& c) {
    if (auto* list = dynamic_cast<ListBackedCache*>(&c)) return list->checkInvariants();
    return static_cast<LfuCache&>(c).checkInvariants();
}

CachePtr filled(PolicyType p, std::size_t capacity, std::size_t count) {
    CachePtr c = CacheFactory::create(p, capacity);
    for (std::size_t i = 0; i < count; ++i)
        c->put(longStr("key" + std::to_string(i)), longStr("val" + std::to_string(i)));
    return c;
}

void assignFromAny(ICache& target, const ICache& source) {
    if (auto* list = dynamic_cast<ListBackedCache*>(&target)) list->assignFrom(source);
    else static_cast<LfuCache&>(target).assignFrom(source);
}

struct Scenario {
    std::string name;
    std::function<CachePtr()> make;
    std::function<void(ICache&)> op;
};

#define SCENARIO_CHECK(cond)                                                                    \
    do {                                                                                        \
        if (!(cond)) {                                                                          \
            std::cerr << __FILE__ << ":" << __LINE__ << ": [" << s.name << "] failure point k=" \
                      << k << ": " #cond "\n";                                                  \
            std::exit(1);                                                                       \
        }                                                                                       \
    } while (0)

// Runs the scenario once per allocation it performs, failing that allocation each time.
void faultInjection(const Scenario& s) {
    std::size_t failurePoints = 0;
    for (long k = 0; k < 500; ++k) {
        const std::size_t liveBefore = g_news - g_deletes;
        bool threw = false;
        {
            CachePtr c = s.make();
            const auto before = c->snapshot();
            const CacheStats statsBefore = c->stats();
            g_countdown = k;  // the k-th allocation from now on fails
            try {
                s.op(*c);
            } catch (const std::bad_alloc&) {
                threw = true;
            }
            g_countdown = -1;
            if (threw) {
                ++failurePoints;
                const auto after = c->snapshot();
                SCENARIO_CHECK(after.size() == before.size());
                for (std::size_t i = 0; i < after.size(); ++i)
                    SCENARIO_CHECK(after[i].key == before[i].key &&
                                   after[i].value == before[i].value);
                SCENARIO_CHECK(c->stats().hits == statsBefore.hits);
                SCENARIO_CHECK(c->stats().misses == statsBefore.misses);
                SCENARIO_CHECK(c->stats().evictions == statsBefore.evictions);
                SCENARIO_CHECK(c->size() == before.size() && valid(*c));
            }
        }
        SCENARIO_CHECK(g_news - g_deletes == liveBefore);  // nothing leaked, not even on failure
        if (!threw) break;  // the operation needs fewer than k allocations
    }
    if (failurePoints == 0) {
        std::cerr << "[" << s.name << "] the operation never allocated: the scenario is vacuous\n";
        std::exit(1);
    }
}

std::string policyName(PolicyType p) {
    return p == PolicyType::FIFO ? "FIFO" : p == PolicyType::LRU ? "LRU" : "LFU";
}

void faultInjectionTests() {
    std::vector<Scenario> scenarios;
    for (const PolicyType p : {PolicyType::FIFO, PolicyType::LRU, PolicyType::LFU}) {
        const std::string n = policyName(p);
        scenarios.push_back({n + ": put new key, room left", [=] { return filled(p, 4, 2); },
                             [](ICache& c) { c.put(longStr("new"), longStr("v")); }});
        scenarios.push_back({n + ": put new key, full (eviction)", [=] { return filled(p, 2, 2); },
                             [](ICache& c) { c.put(longStr("new"), longStr("v")); }});
        scenarios.push_back({n + ": put existing, longer value", [=] { return filled(p, 2, 2); },
                             [](ICache& c) {
                                 c.put(longStr("key0"), longStr(std::string(60, 'n')));
                             }});
        scenarios.push_back({n + ": get hit (copies the value)", [=] { return filled(p, 2, 2); },
                             [](ICache& c) { c.get(longStr("key1")); }});
        scenarios.push_back({n + ": assignFrom another cache", [=] { return filled(p, 4, 1); },
                             [](ICache& c) {
                                 CachePtr source = filled(PolicyType::LRU, 4, 3);
                                 assignFromAny(c, *source);
                             }});
    }
    // LFU paths that need a new frequency bucket
    scenarios.push_back({"LFU: get promotes into a new bucket",
                         [] { return filled(PolicyType::LFU, 4, 3); },
                         [](ICache& c) { c.get(longStr("key1")); }});
    scenarios.push_back({"LFU: put (full) when every entry has frequency >= 2",
                         [] {
                             CachePtr c = filled(PolicyType::LFU, 2, 2);
                             c->get(longStr("key0"));
                             c->get(longStr("key1"));
                             return c;
                         },
                         [](ICache& c) { c.put(longStr("new"), longStr("v")); }});
    scenarios.push_back({"LFU: put (room left) when no frequency-1 bucket exists",
                         [] {
                             CachePtr c = filled(PolicyType::LFU, 4, 2);
                             c->get(longStr("key0"));
                             c->get(longStr("key1"));
                             return c;
                         },
                         [](ICache& c) { c.put(longStr("new"), longStr("v")); }});
    scenarios.push_back({"LFU: assignFrom another LFU (frequencies kept)",
                         [] { return filled(PolicyType::LFU, 4, 1); },
                         [](ICache& c) {
                             CachePtr source = filled(PolicyType::LFU, 4, 3);
                             source->get(longStr("key2"));
                             assignFromAny(c, *source);
                         }});
    for (const Scenario& s : scenarios) faultInjection(s);
}

// ---- steady state: no allocations -------------------------------------------------------

std::size_t allocationsDuring(const std::function<void()>& work) {
    const std::size_t before = g_news;
    work();
    return g_news - before;
}

void steadyStateAllocatesNothing() {
    for (const PolicyType p : {PolicyType::FIFO, PolicyType::LRU, PolicyType::LFU}) {
        const std::string n = policyName(p);
        std::vector<std::string> keys;  // short keys and values stay inside std::string (no heap)
        for (int i = 0; i < 400; ++i) keys.push_back("k" + std::to_string(i));
        const std::string value = "v";

        CachePtr c = CacheFactory::create(p, 100);
        for (int i = 0; i < 100; ++i) c->put(keys[static_cast<std::size_t>(i)], value);

        // a full cache evicts on every new key: the victim's node and index entry are reused
        CHECK(allocationsDuring([&] {
                  for (std::size_t i = 100; i < 400; ++i) c->put(keys[i], value);
              }) == 0);
        CHECK(c->stats().evictions == 300);

        // the cache now holds keys 300..399
        CHECK(allocationsDuring([&] {
                  // updates of existing keys
                  for (std::size_t i = 0; i < 1000; ++i) c->put(keys[300 + i % 100], value);
              }) == 0);
        const std::size_t hotGetAllocations = allocationsDuring([&] {
            for (std::size_t i = 0; i < 1000; ++i) c->get(keys[399]);  // one hot key
        });
        const std::size_t spreadGetAllocations = allocationsDuring([&] {
            for (std::size_t i = 0; i < 1000; ++i) c->get(keys[300 + i % 100]);
        });
        if (p == PolicyType::LFU) {
            CHECK(hotGetAllocations <= 1);     // at most the one bucket the hot key moves into
            CHECK(spreadGetAllocations <= 12); // a handful of new frequency buckets, then none
        } else {
            CHECK(hotGetAllocations == 0 && spreadGetAllocations == 0);
        }
        CHECK(valid(*c));
        (void)n;
    }
}

// LFU: a single hot entry climbing through frequencies must not allocate once per GET
// (it used to allocate and free a bucket on every call).
void lfuHotKeyDoesNotChurnBuckets() {
    CachePtr c = CacheFactory::create(PolicyType::LFU, 10);
    c->put("hot", "v");
    c->put("cold", "v");
    c->get("hot");  // moves "hot" out of the shared bucket (one allocation, once)
    CHECK(allocationsDuring([&] {
              for (int i = 0; i < 100000; ++i) c->get("hot");
          }) == 0);
    CHECK(static_cast<LfuCache&>(*c).frequencyOf("hot").value() == 100002);
    CHECK(static_cast<LfuCache&>(*c).checkInvariants());
}
} // namespace

int main() {
    faultInjectionTests();
    steadyStateAllocatesNothing();
    lfuHotKeyDoesNotChurnBuckets();
    return 0;
}
