# CLI, workloads, comparison, and chart outputs

This note documents the implementation currently present in `src/cli`, `src/workload`,
`src/report`, and `scripts`. It supersedes older CLI limitations described in the appendix
of `chameleonCatch report.pdf`.

## CLI command coverage

The command handler registers `CREATE`, `SEED`, `GENERATE`, `PUT`, `GET`, `REMOVE`,
`CLEAR`, `DISPLAY`, `STATS`, `COMPARE`, `REPLAY`, and `MODE`; `EXIT` is handled directly.
`GENERATE` and `SEED` do not require a cache. `REPLAY` and `COMPARE` do.

- `SEED <number>` stores a non-negative 64-bit seed. The default is 42.
- `GENERATE HOTSET <requests> <hot-set-size> <file>` writes a repeated hot-set trace.
- `GENERATE SCAN <requests> <hot-set-size> <file>` writes a hot-set / one-pass scan /
  hot-set trace (three phases).
- `GENERATE CHANGING <requests> <hot-set-size> <phase-length> <file>` writes a trace
  whose hot-key range changes after each phase.

All three CLI generators use the corresponding `...WithWrites` generator and its default
20% PUT rate; other requests are GETs. They use `std::mt19937_64` initialized from the
stored seed and persist the resulting requests through `WorkloadIO::save`.

The workload library also exposes GET-only `repeatedHotSet`, `sequentialScan` (a seeded
circular walk over a key space), `changingHotSet`, and `hotSetScanHotSet`. Its `...WithWrites`
variants add a configurable PUT percentage (default 20%). The CLI's `SCAN` command
specifically selects `hotSetScanHotSetWithWrites`, not the separate circular
`sequentialScanWithWrites` helper. The standalone adaptive experiment has its own three
synthetic traces: Repeated Hot Set (70% of requests to three hot keys and 30% to 40 cold
keys), Sequential Scan (hot-set / one-time scan / hot-set), and Changing Hot Set (four
phases alternating hot sets and ring walks).

### What SEED does and does not affect

`SEED` affects only a later `GENERATE` command. It does not alter `REPLAY` or `COMPARE`:
those commands read the request sequence from the named workload file. Once a workload
file has been generated, replaying or comparing that file is determined by its contents,
not by the current seed. Changing the seed without generating a new file therefore does
not change either command's results.

## Replay and comparison behavior

`REPLAY <file>` applies the file's GET, PUT, and REMOVE operations to the current cache.
It reports statistics for that replay separately from the cache's accumulated totals.
Only GET requests contribute hit/miss counts and the adaptive evaluation window.

`COMPARE <file>` loads the trace once and runs it against fresh caches at the current
cache capacity: FIFO, LRU, LFU, and ADAPTIVE. The adaptive cache uses its default W=100
and E=25. The report includes hits, misses, evictions, hit rate, and policy switches
(the fixed policies have no switch count). The current cache and its statistics are not
modified by comparison.

Implemented cache policies are FIFO, LRU, LFU, and ADAPTIVE. ADAPTIVE evaluates FIFO
and LRU shadows; LFU is a separate fixed policy and is not one of the adaptive candidates.

## CSV and SVG experiment outputs

`adaptive_experiment` writes `results/adaptive_experiment.csv` for its single-seed run
(seed 1). The CSV has the columns `section,workload,policy,W,E,hits,misses,hit_rate,
evictions,evaluations,switches`, with comparison, window-size-sweep, and
evaluation-interval-sweep rows. It also writes the human-readable
`results/adaptive_experiment.txt`. `plot_results` reads that CSV and writes three SVG
charts under `docs/report/charts/`: workload comparison, window-size effect, and
evaluation-interval effect. The charts plot hit rate; they are generated from the CSV,
not hand-entered benchmark values.

`scripts/run_experiments.sh [positive-repeat-count]` runs the adaptive experiment,
regenerates the charts, and runs `bench_core` (default 1 repeat for a bounded quick run; pass `5` for best-of-five). It also configures and
builds the required targets in `build/`. It intentionally overwrites the three result
files and the SVG charts listed by the script. `BUILD_JOBS` controls the CMake parallel
job count (default 2). Core benchmark timings are machine-dependent.

## Bonus implementation status

No separate project-specification file was included in the repository archive. The option
labels below follow the existing project decision records (`docs/decisions.md`), rather
than an independently re-read copy of the external specification.

- **Bonus category 1 — LFU cache policy:** implemented in `include/cham/core/lfu_cache.hpp`, exercised by core
  LFU/model tests and CLI LFU tests. New entries start at frequency 1; successful GETs
  increase frequency; eviction chooses the lowest frequency with LRU tie-breaking.
- **Bonus category 2 — CSV output and SVG charts (instead of GUI):** implemented by
  `scripts/adaptive_experiment.cpp` and `scripts/plot_results.cpp`, with checked-in
  output artifacts under `results/` and `docs/report/charts/`.
- **GUI option:** a Qt Widgets GUI is implemented as the optional `cham_gui` target
  (`src/web/main_window.cpp`, `src/web/gui_main.cpp`, `include/cham/web/main_window.hpp`).
  It is built only with `-DCHAM_BUILD_GUI=ON` and needs Qt5 or Qt6. The browser-based
  UI described in `web/README.md` is a planned design only and is not implemented.

## Technical PDF status

`chameleonCatch report.pdf` is a checked-in, generated PDF. No editable source or
reproducible PDF-generation instructions for that document are present in this
repository, so it has not been regenerated. Its final limitations appendix is stale: it
says that the CLI has no `GENERATE` command (and therefore treats `SEED` as only stored),
and that `COMPARE` omits ADAPTIVE. The implementation and tests show those
statements are no longer correct. Use this file and the current source/tests as the
up-to-date CLI reference; the PDF itself remains unchanged pending its original source.
