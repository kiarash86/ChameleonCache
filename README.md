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
