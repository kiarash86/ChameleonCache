# ChameleonCache

A C++17 cache engine implementing FIFO, LRU, LFU, and Adaptive replacement policies.

## Project Status

# ChameleonCache

A C++17 cache engine implementing FIFO, LRU, LFU and an adaptive replacement policy.

## Project status

- **core** (list, FIFO, LRU, LFU, policy conversion): implemented and tested.
- **adaptive**, **workload**, **cli**: in progress.

## Build and test

```bash
cmake -S . -B build -DCHAM_SANITIZE=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Useful options: `-DCMAKE_BUILD_TYPE=Release` (the tests also pass without `assert`),
`-DCHAM_WARNINGS_AS_ERRORS=ON`.

## Core benchmark

```bash
g++ -std=c++17 -O2 -Iinclude scripts/bench_core.cpp -o bench_core && ./bench_core
```

## Documentation

- `docs/architecture.md`: layers and the core design.
- `docs/decisions.md`: design decisions to be confirmed by the team.
- `docs/core-audit.md`: findings and evidence from the core audit.
- `docs/report/`: report sections.

The main project components have been implemented:

- **Core:** Custom data structures, FIFO, LRU, LFU, and policy conversion.
- **Adaptive:** Adaptive replacement using a sliding GET window and independent shadow caches.
- **Workloads:** Repeated Hot Set, Sequential Scan, and Changing Hot Set generators.
- **CLI:** Cache management, workload replay, policy comparison, and experiment commands.
- **Reports:** Performance measurements, adaptive experiments, CSV results, and SVG charts.

## Build and Test

```bash
cmake -S . -B build -DCHAM_SANITIZE=ON -DCHAM_BUILD_TESTS=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

For an optimized build:

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release -j
ctest --test-dir build-release --output-on-failure
```

## Run

Start the command-line application:

```bash
./build/chameleon
```

Available commands include:

`CREATE`, `PUT`, `GET`, `REMOVE`, `DISPLAY`, `STATS`, `MODE`, `CLEAR`, `SEED`, `REPLAY`, `COMPARE`, and `EXIT`.

## Run Experiments

Run the experiment script:

```bash
./scripts/run_experiments.sh
```

The script builds and runs the adaptive experiments, core benchmarks, and SVG chart generator.

Generated results are saved in `results/`.

## Documentation

- `docs/architecture.md`: Project architecture and component relationships.
- `docs/decisions.md`: Design decisions.
- `docs/core-audit.md`: Core audit findings.
- `docs/report/core.md`: Core implementation, complexity, tests, and benchmarks.
- `docs/report/adaptive.md`: Adaptive policy experiments and analysis.
- `docs/report/charts/`: Generated SVG charts.
- `results/`: Experimental output and CSV data.
