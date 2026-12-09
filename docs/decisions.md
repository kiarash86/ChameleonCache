# Architecture Decision Records

Initial decisions (to be confirmed by all team members):

1. List order: front is newest/MRU; back is the next eviction candidate.
2. Insertion into a full cache evicts before inserting.
3. Manual REMOVE does not increment eviction statistics.
4. Shadow caches use cache-aside behavior: after a shadow miss, insert the requested key.
5. Switching FIFO/LRU preserves entries, list order and main-cache statistics.
6. Hit rate is hits / (hits + misses); display N/A before the first GET.
7. Only GET operations contribute to hit/miss statistics and the adaptive window.
8. Workload files use one request per line: GET key, PUT key value, REMOVE key.
9. Adaptive defaults: W=100, E=25, initial policy FIFO.
10. Random workload generation uses an explicit std::mt19937_64 seed.
11. LFU (bonus): a new entry starts with frequency 1; only a successful GET increases it.
    PUT on an existing key changes the value and counts as a use for recency, but does
    not change the frequency.
12. LFU eviction removes the lowest-frequency entry; ties go to the least recently used.
    REMOVE drops the entry together with its frequency and is not an eviction.
13. LFU snapshot order is hottest first, so the last element is the next eviction victim.
14. Policy conversion (`CacheFactory::convert`): FIFO/LRU -> LFU gives every entry
    frequency 1 and keeps the order; LFU -> FIFO/LRU keeps the snapshot order and drops
    frequencies; LFU -> LFU keeps frequencies. Statistics are always preserved.
15. The adaptive policy (FIFO vs LRU) does not include LFU.
16. Exception safety: every operation of the caches is all-or-nothing. The only exception
    they can throw is std::bad_alloc (constructors and restore functions also throw
    std::invalid_argument for invalid input, before changing anything). Verified by fault
    injection in tests/core/alloc_test.cpp.
17. `clear()` removes all entries and also resets the statistics. The spec says CLEAR clears
    entries and ordering structures but is silent about statistics; the adaptive module
    needs fresh counters for its shadow caches. To confirm: if the CLI's CLEAR must keep the
    statistics, add a separate `resetStats()` instead of changing this.
18. The hash index stores each key once, as a std::string_view into the key held by the list
    node (rule: erase or re-key the index entry before the node's key changes or the node is
    destroyed). It is sized up front for min(capacity, 2^20) entries at load factor 0.5, so
    filling a cache of that size never rehashes.
19. Commands (`get`, `put`, `remove`, `clear`) are not [[nodiscard]]: they are called for their
    effect and the result may be ignored, e.g. when a shadow cache replays requests.
20. A capacity typed by the user must go through `CacheFactory::checkedCapacity(long long)`
    before it becomes a std::size_t, so that "-1" is rejected instead of wrapping around.

Review and approve these decisions during the team's interface-design session.
