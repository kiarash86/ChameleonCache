# Core audit

Audit of everything under `include/cham/core/`, `tests/`, `scripts/bench_core.cpp`, the CMake
files, the CI workflow and the docs. Baseline for all "before" numbers: revision `0174eb8` (the
state of this branch before the audit). Some findings are in code written earlier on this same
branch; they are marked *(earlier commit)*.

## How it was checked

| Method | What it showed |
|---|---|
| Line-by-line read of every file | design findings R3-R8, T4-T6 |
| Strict compilation (`-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wold-style-cast -Woverloaded-virtual -Wnull-dereference -Wuseless-cast -Wlogical-op ...`, `-O0` and `-O2`) | only two `-Wsign-conversion` warnings, both in tests |
| ASan + UBSan + LeakSanitizer, libstdc++ debug mode, Release (`-DNDEBUG`) | no errors, no leaks |
| **Fault injection**: make the k-th `operator new` call fail, for every k | R1, R2 (see below) |
| Randomized differential tests against naive reference models | cache behaviour matches the model |
| **Mutation testing**: 53 deliberate bugs injected into the final code | all 53 are caught by the tests |
| A/B benchmarks (same source, old vs new headers, alternating runs) | P1-P5 |

## Correctness and robustness

| ID | Severity | Finding and evidence (baseline) | Fix |
|---|---|---|---|
| R1 | High | **A failed allocation leaves a cache broken or changed.** Fault injection, same result for FIFO, LRU and LFU: `put` of a new key into a cache with room: 2 of 9 failure points break the list/index invariant (node in the list, missing from the index). `put` into a full cache: 5 of 10 failure points evict the victim but never insert the new key. `get` hit: 1 of 3 failure points (LFU: 2 of 4) count the hit and reorder entries although the exception reaches the caller. | Every operation is all-or-nothing (ADR 16): copies and allocations first, then a non-throwing commit. Proven by `alloc_test.cpp` (19 scenarios, every allocation point). |
| R2 | Medium *(earlier commit)* | **A failed `restore` wiped the cache** in FIFO/LRU (it cleared first, then detected a duplicate key): a FIFO cache with 2 entries had 0 afterwards, while LFU's version left it untouched. The existing test did not notice because it ran on an already empty cache. | Validate first, build the new state on the side, swap it in (O(1), cannot throw). `failedRestoreChangesNothing` now runs on populated caches for all policies. |
| R3 | Medium | **The list's ownership guard is unsound.** `ownsRealNode` reads the node to decide whether to trust it, so a dangling node is a use-after-free inside the guard itself (ASan: heap-use-after-free in `ownsRealNode` on `erase(n); erase(n);`). It also made every node 16 bytes bigger (`sizeof(Node)` = 96). | Removed. The contract is documented as for `std::list`. Node is 80 bytes. |
| R4 | Low-Medium | Node internals were public: `prev`, `next`, `sentinel`, and `key`. Editing a key in place would silently desynchronize the index. | Links are private, `key()` is read-only, the only way to change a key is `replace()`. |
| R5 | Low | `checkInvariants()` trusted the list's size counter and walked only forward, so a wrong `prev` chain could go unnoticed. | `DoublyLinkedList::isConsistent()` walks both directions and checks the counter. The caches also check that every index key points at its own node's key. |
| R6 | Low | `restore` and `convert` copied every entry twice, and `convert` used `static_cast`/`dynamic_cast` on concrete types inside the factory. | By-value parameters + move, `assignFrom` in each class, `convertTo<C>` without casts. |
| R7 | Low | `[[nodiscard]]` on `get`/`put`/`remove` forces `(void)` on every legitimate fire-and-forget call (e.g. shadow-cache replay). | Removed from commands, kept on queries (ADR 19). |
| R8 | Low | A negative capacity converted to `std::size_t` wraps to a gigantic capacity instead of failing, but the spec requires `CREATE` with a value <= 0 to be an error. | `CacheFactory::checkedCapacity(long long)` (ADR 20). |

## Tests, build and style

| ID | Finding | Fix |
|---|---|---|
| T1 | Model tests used one-character keys only: heap-allocated strings and the small-string boundary (15/16/17 characters) were never exercised, which matters now that the index points into node-owned strings. | `helpers/strings.hpp` (keys of length 0-40), longer runs, `edge_cases_test.cpp`. |
| T2 | No test of exception safety or allocation behaviour. | `alloc_test.cpp`: fault injection and "steady state allocates nothing". |
| T3 | The old `policy_switch_test` passed vacuously for failed restores (see R2). | Fixed with R2. |
| T4 | Tests were registered in the top-level `CMakeLists.txt` *(earlier commit)* although `tests/CMakeLists.txt` exists for that; CI ran only a Debug+sanitizer build. | Moved to `tests/CMakeLists.txt`; CI also builds Release, where `assert` is compiled out. |
| T5 | Warning flags used `$<CXX_COMPILER_ID:GNU,Clang>`, which does not match AppleClang, while the sanitizer option used a regex that does. | One `MATCHES "GNU|Clang"` condition; optional `CHAM_WARNINGS_AS_ERRORS`. |
| T6 | 37 lines were longer than the 100 columns of `.clang-format`, include order did not follow `SortIncludes: CaseSensitive`, some standard headers were only included transitively. | Fixed by hand (clang-format is not available here; see limits below). |

## Performance (measured, baseline -> final)

| ID | Result |
|---|---|
| P1 | **No rehash while filling.** Filling a 1,000,000-entry cache caused 8 index rehashes (22.7 MB reallocated); the slowest single `put` took 90-140 ms. Now 0 rehashes (0 allocations >= 64 KiB while filling) and the slowest `put` is 0.15-3.9 ms across runs. The few remaining slow puts (tens in a million) are not rehashes; their cause (probably page faults or OS scheduling) was not investigated. |
| P2 | **Evicting `put`: 2.00 allocations -> 0** (the victim's node and index entry are reused; asserted by `alloc_test.cpp`). LFU: a repeated `get` of one hot key allocated and freed a bucket on every call (1.00 allocation per `get`) -> 0 (the bucket is relabelled in place). |
| P3 | **Memory** per entry with 1,000,000 short entries (`mallinfo2`, including the bucket array): FIFO/LRU 187.6 -> 161.2 bytes (-14%), LFU 203.6 -> 177.2 bytes (-13%). New breakdown: list node 96 + index node 48 + buckets 17.2. |
| P4 | **Speed**: minimum over 4 alternating runs x 12 repeats, `get`/`put` between 0.69x and 0.99x of the old time (1-31% faster) for n = 10,000 and 100,000, no cell slower. Throughput gains are modest: glibc's per-thread cache makes malloc/free of equal-size blocks cheap, so the main benefits are latency, allocation count and memory. |
| P5 | **A regression I introduced and then fixed**: the first version reserved buckets for exactly `capacity` entries, which raised the load factor of a full index to 0.93 (the old, incrementally grown index had 0.58 at n = 100,000) and made `get` 1.19-1.27x *slower* for FIFO/LRU at n = 100,000. Fixed with `max_load_factor(0.5)` (+8 bytes per entry for buckets). |

Reproduce: `scripts/bench_core.cpp` (see README). Absolute numbers depend on the machine and
fluctuate between runs (single-core VM here); only ratios from alternating runs are quoted.

## What was not verified

- `cmake`/`ctest` were not available: the CMake files were checked by script (every registered
  path exists, every `*_test.cpp` is registered, each registered test builds and passes with
  g++) but never run by CMake.
- Only GCC 13 on Linux x86-64. No clang, MSVC, macOS, 32-bit; no valgrind, cppcheck, clang-tidy.
  GCC's `-fanalyzer` reports "leaks" inside libstdc++'s hash table; LeakSanitizer confirms
  they are false positives.
- `clang-format` was not run. Run `clang-format -i` on the changed files before pushing; it will
  also reflow one-line function bodies, because `.clang-format` sets
  `AllowShortFunctionsOnASingleLine: Empty`.

## API changes teammates should know

- `ICache`: not copyable; `get`/`put`/`remove`/`clear` are no longer `[[nodiscard]]`.
- `CacheStats`: new `requests()` and `missRate()`; `hitRate()` is still a fraction in [0, 1] or
  `std::nullopt` ("N/A").
- `PolicyType::LFU` (appended last); `LfuCache`; `FifoCache`/`LruCache`/`LfuCache::assignFrom`.
- `CacheFactory::convert(source, policy)` and `CacheFactory::checkedCapacity(long long)`.
- Open question for the team: should `CLEAR` also reset the statistics (ADR 17)?
