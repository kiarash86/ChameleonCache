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

Review and approve these decisions during the team's interface-design session.
