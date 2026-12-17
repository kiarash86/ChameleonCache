# ChameleonCache

A C++17 cache engine implementing FIFO, LRU, LFU and an adaptive replacement policy.

## Project status

- **core** (list, FIFO, LRU, LFU, policy conversion): implemented and tested.
- **adaptive** (ring buffer, policy evaluator, adaptive cache, W/E experiment): implemented and tested.
- **workload**, **cli**: in progress (open pull request).
- **web app** (bonus, local GUI): not started.

## Build and test

```bash
cmake -S . -B build -DCHAM_SANITIZE=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Useful options: `-DCMAKE_BUILD_TYPE=Release` (the tests also pass without `assert`),
`-DCHAM_WARNINGS_AS_ERRORS=ON`.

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
- `docs/report/`: report sections.
