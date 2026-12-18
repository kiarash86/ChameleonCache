# Report: the adaptive policy (FIFO or LRU, chosen at run time)

Every number in this section comes from the real output of `scripts/adaptive_experiment.cpp` (how to repeat the runs: section 9). Explanations that were not measured are marked "design analysis" or "probably".

## 1. Algorithm

`AdaptiveCache` is an `ICache` that owns one real cache (FIFO or LRU) and gives every operation to it. It has two parameters: W (window size) and E (evaluation interval). Defaults: W=100, E=25, and the first policy is FIFO.

1. Every GET: the key is saved in a `RingBuffer` of size W (the oldest key makes room for the newest). PUT and REMOVE are never saved in the window.
2. The first evaluation happens exactly at GET number W, then after every E new GETs (condition `(gets - W) % E == 0`, decision 22).
<<<<<<< HEAD
3. At every evaluation two new, empty shadow caches are built, one FIFO and one LRU, with exactly the capacity of the real cache (from `CacheFactory`).
=======
3. At every evaluation two new, empty shadow caches are built, one FIFO and one LRU (from `CacheFactory`). They behave as if they had the capacity of the real cache, but they are built with `min(capacity, window size)` entries, because they cannot see more different keys than the window has (decision 39).
>>>>>>> origin/main
4. The W keys of the window are given to both shadows, oldest first, with cache-aside behaviour (section 2).
5. The shadow with more hits wins. Both shadows get the same number of GETs, so this is the same as the higher hit rate. On a tie the current policy stays (decision 25).
6. If the winner differs from the current policy, the policy of the real cache is changed and `switches()` grows by one. `evaluations()` counts every evaluation.
7. The statistics of the shadows (hit, miss, eviction) are never added to the statistics of the real cache: the shadows are separate objects with their own statistics.

A policy change uses `CacheFactory::convert`: the new cache gets the same entries, the same order and the same statistics (decision 23). A manual `setPolicy()` is not counted in `switches()`, only changes decided by an evaluation are (decision 27).

## 2. The cache-aside decision in the shadows

The project text does not say what a shadow does on a miss. We decided that after a miss the key is put in the shadow with the dummy value `"1"` (decisions 4 and 25). Reason: a new shadow is empty, and if keys never enter it after a miss, no GET can ever hit, both shadows always have zero hits, and the evaluation means nothing. The experiments below use the same behaviour for the real cache (after a miss, the same key is put).

## 3. Experiment setup

- Cache capacity: 6. Number of requests: 4000. Every request is a GET, and after a miss the key is put. Hits and misses are counted from GET only.
- Random generator: `std::mt19937_64` with the seed as input. The results are for 10 seeds (1 to 10): mean, smallest and biggest value.
- W=100 and E=25 unless a table says otherwise.

| Workload | How it is generated |
|---|---|
| Repeated Hot Set | 70% of the requests go to 3 hot keys, 30% to 40 cold keys (random) |
| Sequential Scan | 1333 requests on 3 hot keys (round robin), then 1333 new keys that each appear once, then 1334 requests on the same 3 hot keys. No random part, so every seed gives the same sequence |
| Changing Hot Set | four parts of 1000 requests, each with new keys: hot set, ring walk, new hot set, new ring walk |

A ring walk moves on a ring of capacity+1 keys (here 7), 70% forward and 30% backward. In the code this pattern is meant to be worse for LRU and better for FIFO. We did not measure that assumption separately.

## 4. Results over 10 seeds

Hit rate (%), mean (smallest to biggest):

| Workload | FIFO | LRU | Adaptive | Evaluations | Policy changes |
|---|---|---|---|---|---|
| Repeated Hot Set | 58.24 (57.05 to 59.55) | 67.04 (65.45 to 68.62) | 66.85 (65.30 to 68.42) | 157 | mean 1.0 (1 to 1) |
| Sequential Scan | 66.52 | 66.52 | 66.52 | 157 | 0 |
| Changing Hot Set | 61.39 (55.67 to 70.83) | 62.40 (58.95 to 66.47) | 64.85 (60.00 to 69.20) | 157 | mean 8.7 (4 to 14) |

Number of seeds (out of 10) in which Adaptive has more hits:

| Workload | than FIFO | than LRU | than both |
|---|---|---|---|
| Repeated Hot Set | 10 | 0 | 0 |
| Sequential Scan | 0 | 0 | 0 |
| Changing Hot Set | 9 | 8 | 7 |

The number of evaluations is 157 because every run has 4000 GETs: `(4000 - 100) / 25 + 1`.

### Reading the results

- **Changing Hot Set:** the mean of Adaptive is higher than both others: about 2.5 points above LRU and about 3.5 points above FIFO (differences of the means in the table). But the ranges (smallest to biggest) of the three policies overlap, and Adaptive beat both in 7 seeds out of 10, not in all. This is not a claim that Adaptive is always better.
- **Repeated Hot Set:** Adaptive does not reach LRU (66.85 against 67.04) and is not better than LRU in any seed. In all 10 seeds it changed exactly once, from FIFO to LRU. The first policy is FIFO and the first evaluation is at GET 100, so at least the first 100 requests are served by FIFO. This is probably the reason for the small gap to LRU (not measured separately).
- **Sequential Scan:** all three modes give exactly the same result. In the seed 1 run all three have 2661 hits out of 4000 and Adaptive never changed policy. The hits happen only in the two hot-set parts. With this setup (capacity 6, a scan of 1333 keys that are used once) neither policy keeps the hot keys during the scan, so there is nothing to adapt to.

### Policy changes in one run (seed 1, Changing Hot Set)

This run had 157 evaluations and 14 policy changes. Every part has 1000 GETs:

| Part | GET numbers of the policy changes | Count |
|---|---|---|
| 1 (hot set) | 100 (FIFO to LRU) | 1 |
| 2 (ring walk) | 1025, 1125, 1150, 1175, 1250, 1550, 1600, 1900, 1925, 1950, 1975 | 11 |
| 3 (new hot set) | 2075 (FIFO to LRU) | 1 |
| 4 (new ring walk) | 3275 (LRU to FIFO) | 1 |

In the ring-walk part the policy changes often. Example: at GET 1025 the FIFO shadow won with 61 hits against 60 for LRU, and at GET 1125 the result was the other way round, 61 against 66. The difference between the shadows is small in this part and the decision flips quickly. The changes in parts 3 and 4 also come late (GET 2075 and GET 3275, which is 75 and 275 requests after the part starts), because the window still holds keys of the earlier part for some time.

## 5. Effect of W and E

Changing Hot Set, 10 seeds, hit rate of Adaptive (%). The number of evaluations depends only on N, W and E (taken from the seed 1 run).

Effect of W (E=25):

| W | Hit rate (mean, smallest to biggest) | Evaluations | Policy changes (mean) |
|---|---|---|---|
| 10 | 61.14 (55.90 to 64.22) | 160 | 0.8 |
| 20 | 65.79 (61.38 to 71.38) | 160 | 10.0 |
| 50 | 64.98 (59.77 to 70.20) | 159 | 8.4 |
| 100 | 64.85 (60.00 to 69.20) | 157 | 8.7 |
| 200 | 63.99 (59.50 to 71.60) | 153 | 11.7 |
| 400 | 63.53 (59.05 to 68.25) | 145 | 17.4 |

Effect of E (W=100):

| E | Hit rate (mean, smallest to biggest) | Evaluations | Policy changes (mean) |
|---|---|---|---|
| 1 | 65.34 (60.00 to 71.78) | 3901 | 79.7 |
| 5 | 64.67 (58.50 to 70.33) | 781 | 23.1 |
| 10 | 64.92 (58.85 to 69.17) | 391 | 14.1 |
| 25 | 64.85 (60.00 to 69.20) | 157 | 8.7 |
| 50 | 63.51 (58.55 to 71.08) | 79 | 7.1 |
| 100 | 64.61 (59.83 to 71.40) | 40 | 5.3 |
| 200 | 64.54 (59.83 to 71.60) | 20 | 3.7 |

What the tables show:

- W=10 is lower than the others and has few policy changes (mean 0.8). Probably with a window of only 10 GETs the two shadows are often equal, and on a tie the current policy stays (decision 25). This was not measured.
- From W=20 to W=100 the means (65.79, 64.98, 64.85) are much closer to each other than the width of the smallest-to-biggest ranges. With 10 seeds we cannot name a best W.
- A bigger W (200 and 400) gave a lower mean and more policy changes (11.7 and 17.4).
- E: the mean stays between 63.51 and 65.34 and the ranges overlap, but the number of evaluations goes from 20 (E=200) to 3901 (E=1). In this experiment very frequent evaluation showed no clear gain over E=25.
- One seed can mislead: for E=1 the seed 1 run gives 71.78, but the mean of 10 seeds is 65.34. This is why the tables above use 10 seeds.

## 6. Cost

All times in this section come from `scripts/bench_switch.cpp` (full cache, median of 7 runs, `g++ -O2`). Three runs on the same machine differed by up to about 25%, so the size and the growth of the numbers matter, not the last digit.

### Policy change

A change calls `AdaptiveCache::setPolicy`, which uses `CacheFactory::convert`: a new cache is built and every entry is copied into it, so the cost is O(n), n = number of entries. This is what the project text says for a policy change (O(n)). Measured on a full cache:

| Capacity n | Short keys (ms) | Keys of 40 characters (ms) | ns per entry (short keys) |
|---|---|---|---|
| 1,000 | 0.116 | 0.135 | 116.0 |
| 10,000 | 1.306 | 1.594 | 130.6 |
| 100,000 | 21.429 | 22.193 | 214.3 |
| 1,000,000 | 486.711 | 526.890 | 486.7 |
| 2,000,000 | 1231.266 | 1268.790 | 615.6 |

The time grows with n. The time per entry also grows (116 ns to about 490 ns at 1,000,000 entries), probably because the data no longer fits in the CPU caches (hardware effect, not measured separately). For capacity 100,000 one change takes about 21 ms, while one GET hit on a cache of that size takes about 99 ns (same run). While the new cache is built, the old one still exists, so a change needs about twice the memory for a short time (design analysis).

Design analysis, worst case: one evaluation can cause at most one change, so if every evaluation changed the policy, the extra cost would be one change per E GETs. In our experiments (capacity 6, W=100, E=25) there were at most 14 changes in 157 evaluations. We did not measure how often the policy changes with a large capacity.

### Evaluation

<<<<<<< HEAD
The project text says one evaluation is O(W), that is, O(W/E) amortized per request. In our code the cost of one evaluation also depends on the capacity: every evaluation builds two new shadow caches with the capacity of the real cache, and a cache reserves its hash index for `min(capacity, 2^20)` entries when it is built (`reserveForCapacity`). So one evaluation costs O(W + min(capacity, 2^20)). Measured with W=100:

| Capacity n | One evaluation (ms) | Building one empty cache (ms) | One GET hit (ns) |
|---|---|---|---|
| 1,000 | 0.0092 | 0.0002 | 32.5 |
| 10,000 | 0.0229 | 0.0034 | 47.8 |
| 100,000 | 0.2211 | 0.0363 | 99.0 |
| 1,000,000 | 2.6080 | 0.6726 | 237.1 |
| 2,000,000 | 2.5477 | 0.6246 | 270.0 |

The evaluation time grows with the capacity and stops growing at 2,000,000, where the reserve limit (2^20 = 1,048,576 entries) applies. Building one empty cache alone has the same shape, which points to the reserved hash index as the reason. At capacity 100,000 and E=25, one evaluation costs about 0.0088 ms per GET when spread over E GETs (0.2211 / 25, derived from the table), compared with about 99 ns for a GET hit. With the small capacities of our experiments (capacity 6) this cost is negligible. We have not changed the code; this is an open point in `docs/decisions.md`.
=======
The project text says one evaluation is O(W), that is, O(W/E) amortized per request. Our first version did not keep this: every evaluation built two new shadow caches with the full capacity of the real cache, and a cache reserves its hash index for `min(capacity, 2^20)` entries when it is built (`reserveForCapacity`), so one evaluation cost O(W + min(capacity, 2^20)). With W=100 it took 0.0092 ms at capacity 1,000, 0.2211 ms at 100,000 and 2.6080 ms at 1,000,000.

We changed this (decision 39). The window holds W GETs, so a shadow never sees more than W different keys, and a shadow with `min(capacity, window size)` entries never evicts earlier than one with the full capacity. Its hits, misses and evictions are exactly the same; a test compares both versions on many windows and capacities. Now one evaluation costs O(W) and does not depend on the capacity. Measured with W=100 (median of 7 runs, `scripts/bench_switch.cpp`):

| Capacity n | One evaluation (ms) | Building one empty cache (ms) | One GET hit (ns) |
|---|---|---|---|
| 1,000 | 0.0084 | 0.0002 | 25.7 |
| 10,000 | 0.0066 | 0.0026 | 54.3 |
| 100,000 | 0.0085 | 0.0323 | 99.7 |
| 1,000,000 | 0.0067 | 0.6143 | 285.5 |
| 2,000,000 | 0.0089 | 1.0927 | 440.4 |

The evaluation time is now about 0.007 to 0.009 ms for every capacity, while building one empty cache still grows with the capacity (the reserved hash index). The evaluation no longer builds a cache of that size. Spread over E=25 GETs, one evaluation costs about 0.0003 ms (about 340 ns) per GET at every capacity, compared with 8.8 microseconds per GET at capacity 100,000 before the change.
>>>>>>> origin/main

### Memory

The window holds W keys. The two shadows exist only during an evaluation.

## 7. Limits

- Adaptive chooses only between FIFO and LRU. LFU does not take part.
- The decision is based on the last W GETs and does not predict the future. If the pattern changes after a decision, the old policy stays until the next evaluation, and because of the window the reaction to a change is late (section 4).
- The shadows start empty at every evaluation. If the capacity is large compared to W, most window requests are first-time (cold) misses for the shadows and the difference between the two policies gets small (design analysis, not measured).
- The cost of one evaluation grows with the capacity, and a policy change costs O(n) (section 6). For very large caches both can be noticeable compared to a single GET.
- A tie does not change the policy, so when both shadows have the same number of hits no decision is made.
- When the difference between the shadows is small, the policy can flip between evaluations that follow each other (example in section 4: the ring-walk part in the seed 1 run).
- If memory runs out during an evaluation, that evaluation is skipped as a whole (it changes nothing and is not counted), and the GET still succeeds (decision 32).
- The results are valid only for this experiment: capacity 6, 4000 requests, three synthetic workloads and 10 seeds. We do not claim that Adaptive is better in every case: on Repeated Hot Set it did not reach LRU, and on Sequential Scan there was no difference.

## 8. Tests

The following behaviour is checked by automated tests (`tests/adaptive/`): the first evaluation is exactly at GET number W and the next ones every E; a tie does not change the policy; a policy change increases the counter; the statistics of the shadows do not leak into the main statistics; PUT and REMOVE are not saved in the window; and the behaviour when memory runs out is checked by fault injection.

## 9. How to repeat the experiments

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target adaptive_experiment
./build/adaptive_experiment --seeds 10     # tables of sections 4 and 5
./build/adaptive_experiment                # seed 1 run with the list of policy changes

g++ -std=c++17 -O2 -Iinclude scripts/bench_switch.cpp src/adaptive/*.cpp -o bench_switch
./bench_switch                             # tables of section 6 (times depend on the machine)
```

For a fixed seed the output of the experiment is always the same (two runs of `--seeds 10` one after the other gave identical output).
