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

Review and approve these decisions during the team's interface-design session.
