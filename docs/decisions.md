# Architecture Decision Records

Status on 2026-12-18: items 1-42 are recorded decisions. Item 23 was closed by item 39.
The team should still review the list together (see the end of the file).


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
    needs fresh counters for its shadow caches. Decided 2026-12-18: the CLI's CLEAR also
    resets the statistics.
    Reason (for the presentation): CLEAR starts a new experiment, so the hit rate of entries that no
    longer exist must not count for the new content. It is the same in every policy and matches
    `AdaptiveCache::clear()` (item 26), where the window is reset too. The CLI says it in its
    message: "Cache cleared. Statistics were reset."
18. The hash index stores each key once, as a std::string_view into the key held by the list
    node (rule: erase or re-key the index entry before the node's key changes or the node is
    destroyed). It is sized up front for min(capacity, 2^20) entries at load factor 0.5, so
    filling a cache of that size never rehashes.
19. Commands (`get`, `put`, `remove`, `clear`) are not [[nodiscard]]: they are called for their
    effect and the result may be ignored, e.g. when a shadow cache replays requests.
20. A capacity typed by the user must go through `CacheFactory::checkedCapacity(long long)`
    before it becomes a std::size_t, so that "-1" is rejected instead of wrapping around.
21. Adaptive module: `AdaptiveCache::policy()` returns `ADAPTIVE`; the FIFO/LRU policy
    that is really used now is `activePolicy()`.
22. Evaluation time: the first evaluation happens exactly at GET number W, then at W+E, W+2E, ...
    (`(gets - W) % E == 0`). PUT and REMOVE are not saved in the window and do not count.
23. A policy change builds a new cache with `CacheFactory::convert`, so entries, their order and
    the statistics are kept. It costs O(n), n = number of entries. This is what the project text
    says for a policy change (page 10: "a policy change is O(n)"). The new cache is built first,
    so if it throws nothing has changed. Measured with `scripts/bench_switch.cpp` (full cache,
    median of 7 runs): about 21 ms for capacity 100,000 (short keys; about 22 ms with 40-character
    keys), and 0.12 ms for capacity 1,000; the numbers are in docs/report/adaptive.md, section 6.
    CLOSED: the code stays as it is. An O(1) switch that only changes the hit behaviour was an
    idea of our own design notes, not a requirement of the project text.
24. `AdaptiveCache` keeps its own copy of the statistics (`stats_`), refreshed after every
    operation, so a `const CacheStats&` taken by the caller stays valid after a policy change.
25. `PolicyEvaluator::evaluate(window, capacity, current)` is a pure function: two new empty
    shadows (FIFO, LRU), cache-aside replay with the dummy value "1", winner = more hits
    (both get the same number of GETs, so this equals the hit rate); equal hits keep `current`.
26. `AdaptiveCache::clear()` empties the cache and the window and resets W/E counters, the
    last evaluation and the statistics. The active policy is kept (a mode, not data).
27. `setPolicy()` (manual change) is not counted in `switches()`; only changes decided by an
    evaluation are counted. `evaluations()` and `switches()` are kept for the Changing Hot Set report.
28. CLI output format follows the example output in the user-interface part of the project text
    (the text says the design of commands and output is ours, and the example is only for
    understanding, so we copied its wording): `HIT: v`, `MISS: key not found`, `OK` or
    `OK  (evicted X)` for PUT, `OK  (removed)` or `NOT PRESENT (no change)` for REMOVE. Hit and miss
    counts in REPLAY come from GET only (same rule as item 7).
29. `CREATE n` needs only the capacity; the policy defaults to FIFO. A policy can be given as an
    optional second word (`FIFO`, `LRU`, `LFU`, `ADAPTIVE`) and changed later with `MODE`.
30. Bonus, second category (15 points): the available alternatives are a local web app (GUI)
    or CSV output and charts. The implemented project option is CSV output plus SVG charts;
    the GUI alternative is not implemented. The CSV is produced by `adaptive_experiment` and
    consumed by `plot_results` (see `docs/report/cli-workloads.md`).
31. HTML/CSS/JavaScript approval was recorded by the team, but does not indicate that a GUI
    was delivered; the selected implemented alternative is CSV and SVG charts (item 30).
32. `AdaptiveCache::get()` is all-or-nothing: the copy of the key for the window and the real GET
    come first, and storing the key in the window cannot throw. If memory runs out during an
    evaluation, that evaluation is skipped as a whole (nothing changes, it is not counted in
    `evaluations()`), the GET still succeeds, and the next evaluation happens after E more GETs.
    Checked by fault injection in tests/adaptive/test_adaptive_alloc.cpp.

33. `DISPLAY` prints the mode and the order (items 1, 13: first line is newest/most useful, last line is the
    next eviction victim). For ADAPTIVE it also shows the active policy and uses its order.
34. `SEED` needs no cache. `GENERATE HOTSET|SCAN|CHANGING ... <file>` builds a workload with the stored
    seed (the generators with 20% writes), saves it with `WorkloadIO::save` and `REPLAY` runs it again.
35. `MODE ADAPTIVE` uses `AdaptiveCache::adoptState`, which converts the current cache (entries, order,
    statistics are kept; a FIFO or LRU cache keeps its policy, an LFU cache starts with FIFO). The window
    and the W/E counters start from zero. This follows items 5 and 23; replaying the entries with `put`
    reversed the order and lost the statistics.
36. `COMPARE` runs FIFO, LRU, LFU and ADAPTIVE on new caches with the capacity of the current cache
    (the adaptive one with the default W=100 and E=25). The table has a Switches column: the number of
    policy changes decided by evaluation for ADAPTIVE, and "-" for the fixed policies. The main cache
    and its statistics are not changed.
37. `REPLAY` prints the statistics of that run only (statistics after minus before), with the hit rate
    of the run, and one extra line with the totals of the cache. `STATS` keeps showing the totals.
38. The Sequential Scan workload follows the project text: Hot Set, then Scan (every key once), then Hot Set
    again, in three equal parts (`WorkloadGenerator::hotSetScanHotSet`). `GENERATE SCAN <requests>
    <hot-set-size> <file>` produces it. The older `sequentialScan` (a ring of keys) stays for the tests.

39. The shadow caches of an evaluation are built with `min(capacity, window size)` entries (at least 1).
    The window holds W GETs, so a shadow never sees more than W different keys, and a shadow of that
    size never evicts earlier than one with the full capacity: hits, misses and evictions are exactly
    the same (checked against full-capacity shadows in tests/adaptive/test_policy_evaluator.cpp).
    This closes the open point of item 23: one evaluation costs O(W) again, because the hash index of
    a shadow is no longer reserved for `min(capacity, 2^20)` entries. The real cache is not changed.
    Measured with W=100 (`scripts/bench_switch.cpp`, median of 7 runs): before, 0.0092 ms (capacity
    1,000), 0.2211 ms (100,000) and 2.6080 ms (1,000,000); after, 0.0084, 0.0085 and 0.0067 ms.
    The table is in docs/report/adaptive.md, section 6.

40. CLI input is checked before it is used. `CREATE` needs a whole number (`abc`, `5x`, `5.5` and `+5`
    are errors, `-3` and `0` are "capacity must be a positive integer", a number that does not fit
    is "capacity is too large"); `SEED` needs a non-negative whole number (`-1` is an error and is
    never turned into 2^64-1); an unknown policy is named in the message. Every message says what
    was wrong and what is expected.
41. Command lines may contain double quotes: `PUT D "hello   world"` keeps the spaces (`\"` and `\\`
    work inside quotes). Without quotes, `PUT D hello world` joins the words with one space. A quote
    that is not closed is an error, not a crash.
42. The program (`chameleon`) has a prompt `cache> ` and a message at the end of the input
    (Ctrl+D) in interactive mode. `chameleon <file>` runs the commands of a script file without
    prompt, banner or end message, so its output can be compared in tests and demos.

Review these decisions together in the next team meeting.