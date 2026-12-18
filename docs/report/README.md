# Technical report materials

The editable report material currently available in this repository is split across
`core.md`, `adaptive.md`, and `cli-workloads.md`. The latter records current CLI behavior,
workload generation and seed semantics, CSV/SVG outputs, and the bonus implementation
status.

`../../chameleonCatch report.pdf` is a checked-in generated PDF, but its original
editable source and a reproducible generation process are not included. It has therefore
not been regenerated. Its final appendix contains stale statements about `GENERATE`,
`SEED`, and `COMPARE`; `cli-workloads.md` documents the verified current implementation.

The SVG charts in `charts/` are generated from `results/adaptive_experiment.csv` by
`scripts/plot_results.cpp`. The adaptive report's 10-seed tables were checked against
`adaptive_experiment --seeds 10`; its single-seed output, CSV, and all three checked-in
charts were reproduced byte-for-byte by a fresh run. The core benchmark is hardware- and
load-dependent: the checked-in `results/bench_core.txt` and the historical measurements
in `core.md` are distinct recorded runs, not directly interchangeable. `core.md` states
the machine/compiler for its table; the current validation run used a different container
and was not substituted into those historical tables. An attempt to rerun the full
`bench_switch` matrix with its default seven repeats exceeded the execution time limit, so
the adaptive policy-switch/evaluation timing table was not independently revalidated in
this pass.
