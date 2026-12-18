# ChameleonCache

A C++17 cache engine implementing FIFO, LRU, LFU and an adaptive replacement policy.

## Project status

- **core** (list, FIFO, LRU, LFU, policy conversion): implemented and tested.
- **adaptive** (ring buffer, policy evaluator, adaptive cache, W/E experiment): implemented and tested.
- **workload** (generators, file I/O, replay), **cli**, **report** (COMPARE table, CSV, SVG charts): implemented and tested.
- **bonus**: LFU cache policy and experiment CSV/SVG charts are implemented. The optional GUI is a local web page (`cham_server` + `web/`); no extra library is needed.

## Build and test

```bash
cmake -S . -B build -DCHAM_SANITIZE=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Useful options: `-DCMAKE_BUILD_TYPE=Release` (the tests also pass without `assert`),
`-DCHAM_WARNINGS_AS_ERRORS=ON`.

## Run the GUI (local web page)

```bash
./build/cham_server            # then open http://127.0.0.1:8080 in the browser
```

`cham_server [port] [web_folder]` serves the three files of `web/` (`index.html`, `style.css`, `app.js`) and runs the real C++ cache; the page only shows the answers. It listens on 127.0.0.1 only. On Windows (MSVC command prompt): `build\cham_server.exe`.

## Run the CLI

```bash
./build/chameleon
```

Commands: `CREATE`, `PUT`, `GET`, `REMOVE`, `DISPLAY`, `STATS`, `MODE`, `CLEAR`, `SEED`, `GENERATE`, `REPLAY`, `COMPARE`, `EXIT`.

The prompt is `cache> `; `EXIT` or Ctrl+D quits. The four cache policies are FIFO, LRU, LFU and ADAPTIVE; ADAPTIVE chooses between FIFO and LRU. A value with spaces can be written as `PUT D hello world` or `PUT D "hello   world"` (quotes keep the spaces). `CLEAR` removes all entries and resets the statistics.

To run the commands of a script file (one command per line, no prompt):

```bash
./build/chameleon commands.txt
```

Generate a random workload with a seed, save it and replay it:

```
SEED 42
GENERATE HOTSET 1000 10 workloads/hot.txt
GENERATE SCAN 1000 5 workloads/scan.txt
GENERATE CHANGING 1000 10 250 workloads/changing.txt
CREATE 5 LRU
REPLAY workloads/hot.txt
```

`HOTSET`, `SCAN` and `CHANGING` use the corresponding seeded generators with a 20% PUT rate. `SCAN` is the Sequential Scan scenario: a hot set, then a scan where every key is used once, then the hot set again. The same seed and arguments produce the same workload file. `SEED` affects only later `GENERATE` commands; `REPLAY` and `COMPARE` read the saved file and do not use the current seed. `SEED` and `GENERATE` do not need a cache.

## All experiments (table, CSV and charts)

```bash
./scripts/run_experiments.sh
```

Writes/overwrites `results/adaptive_experiment.txt`, `results/adaptive_experiment.csv`, `results/bench_core.txt`
and the three SVG charts in `docs/report/charts/`. The CSV contains comparison, window-size-sweep and evaluation-interval-sweep rows; the charts are generated from that CSV. Pass an optional positive repeat count for the core benchmark (default 1; pass `5` for a best-of-five run); set `BUILD_JOBS` to control CMake parallelism (default 2).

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
- `docs/report/`: report sections and the current CLI/workload/output reference; `docs/report/charts/`: SVG charts. The checked-in PDF has a stale CLI limitations appendix and cannot be regenerated without its original source; see `docs/report/cli-workloads.md`.
- `results/`: output of the experiments (text and CSV).
