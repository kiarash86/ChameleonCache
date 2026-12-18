# Scripts

Experiment automation and optional plotting helpers belong here.

- `bench_core.cpp`: time of every core operation (see `docs/report/core.md`).
- `adaptive_experiment.cpp`: FIFO vs LRU vs Adaptive and the effect of W and E.
  - `./build/adaptive_experiment` : one run with seed 1, including every policy change.
  - `./build/adaptive_experiment --seeds 10` : the same tables over seeds 1..10 with the mean,
    smallest and biggest hit rate, and in how many seeds Adaptive beats FIFO and LRU.
  The same seed always gives the same requests, so the numbers do not change between runs.
- `bench_switch.cpp`: cost of one policy change and of one evaluation, for capacities from 1,000 to
  2,000,000 (see `docs/report/adaptive.md`, section 6).
  - `g++ -std=c++17 -O2 -Iinclude scripts/bench_switch.cpp src/adaptive/*.cpp -o bench_switch && ./bench_switch`
  The times depend on the machine; the growth with the capacity is what matters.
- `plot_results.cpp`: reads `results/adaptive_experiment.csv` and writes the SVG charts to `docs/report/charts/`.
- `run_experiments.sh`: builds and runs the adaptive experiment, the charts and the core benchmark in one go.
  Run it from anywhere; results go to `results/`. It defaults to one core-benchmark repeat for a quicker complete run; pass `5` for best-of-five, and set `BUILD_JOBS` to control CMake parallelism.
