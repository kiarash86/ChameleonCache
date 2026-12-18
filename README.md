# ChameleonCache

A C++17 cache engine implementing FIFO, LRU, LFU and an adaptive replacement policy.

## Project status

- **core** (list, FIFO, LRU, LFU, policy conversion): implemented and tested.
- **adaptive** (ring buffer, policy evaluator, adaptive cache, W/E experiment): implemented and tested.
- **workload** (generators, file I/O, replay), **cli**, **report** (COMPARE table, CSV, SVG charts): merged, being reviewed against the project text.
- **bonus**: CSV result file and charts (instead of the web app).

## Build and test

```bash
cmake -S . -B build -DCHAM_SANITIZE=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Useful options: `-DCMAKE_BUILD_TYPE=Release` (the tests also pass without `assert`),
`-DCHAM_WARNINGS_AS_ERRORS=ON`.

## Run the CLI

```bash
./build/chameleon
```

Commands: `CREATE`, `PUT`, `GET`, `REMOVE`, `DISPLAY`, `STATS`, `MODE`, `CLEAR`, `SEED`, `REPLAY`, `COMPARE`, `EXIT`.

## All experiments (table, CSV and charts)

```bash
./scripts/run_experiments.sh
```

Writes `results/adaptive_experiment.txt`, `results/adaptive_experiment.csv`, `results/bench_core.txt`
and the SVG charts in `docs/report/charts/`.

## Adaptive experiment

```bash
cmake --build build --target adaptive_experiment && ./build/adaptive_experiment
```

## Core benchmark

```bash
g++ -std=c++17 -O2 -Iinclude scripts/bench_core.cpp -o bench_core && ./bench_core
```

## Documentation

- `docs/architecture.md`: layers and the core design.
- `docs/decisions.md`: design decisions of the team.
- `docs/core-audit.md`: findings and evidence from the core audit.
- `docs/report/`: report sections; `docs/report/charts/`: SVG charts.
- `results/`: output of the experiments (text and CSV).
