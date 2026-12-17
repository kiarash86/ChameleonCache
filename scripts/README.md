# Scripts

Experiment automation and optional plotting helpers belong here.

- `bench_core.cpp`: time of every core operation (see `docs/report/core.md`).
- `adaptive_experiment.cpp`: FIFO vs LRU vs Adaptive and the effect of W and E.
  - `./build/adaptive_experiment` : one run with seed 1, including every policy change.
  - `./build/adaptive_experiment --seeds 10` : the same tables over seeds 1..10 with the mean,
    smallest and biggest hit rate, and in how many seeds Adaptive beats FIFO and LRU.
  The same seed always gives the same requests, so the numbers do not change between runs.
