# ChameleonCache

A C++17 cache engine implementing FIFO, LRU, LFU, and Adaptive replacement policies.

## Project Status

The main project components have been implemented:

- **Core:** Custom data structures, FIFO, LRU, LFU, and policy conversion.
- **Adaptive:** Adaptive replacement using a sliding GET window and independent shadow caches.
- **Workloads:** Repeated Hot Set, Sequential Scan, and Changing Hot Set generators.
- **CLI:** Cache management, workload replay, policy comparison, and experiment commands.
- **Reports:** Performance measurements, adaptive experiments, CSV results, and SVG charts.

## Build and Test

    cmake -S . -B build -DCHAM_SANITIZE=ON -DCHAM_BUILD_TESTS=ON
    cmake --build build -j
    ctest --test-dir build --output-on-failure

## Run

    ./build/chameleon

Available commands:

`CREATE`, `PUT`, `GET`, `REMOVE`, `DISPLAY`, `STATS`, `MODE`, `CLEAR`, `SEED`, `REPLAY`, `COMPARE`, `EXIT`.

## Run Experiments

    ./scripts/run_experiments.sh

## Documentation

- `docs/architecture.md`: Project architecture.
- `docs/decisions.md`: Design decisions.
- `docs/core-audit.md`: Core audit findings.
- `docs/report/core.md`: Core report.
- `docs/report/adaptive.md`: Adaptive report.
- `docs/report/charts/`: Generated SVG charts.
- `results/`: Experimental results and CSV data.
