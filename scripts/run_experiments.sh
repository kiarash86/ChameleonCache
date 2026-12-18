#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build"
RESULT_DIR="$ROOT_DIR/results"

REPEATS="${1:-1}"
BUILD_JOBS="${BUILD_JOBS:-2}"

if [[ ! "$REPEATS" =~ ^[1-9][0-9]*$ ]]; then
    echo "Usage: $0 [positive-repeat-count]" >&2
    exit 2
fi

if [[ ! "$BUILD_JOBS" =~ ^[1-9][0-9]*$ ]]; then
    echo "BUILD_JOBS must be a positive integer (got: $BUILD_JOBS)." >&2
    exit 2
fi

for tool in cmake c++; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "Required tool not found in PATH: $tool" >&2
        exit 127
    fi
done

mkdir -p "$RESULT_DIR"

cat <<'BANNER'
======================================
       ChameleonCache Experiments
======================================
BANNER

echo "[1/4] Configuring project..."
cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DCHAM_BUILD_TESTS=ON

echo "[2/4] Building adaptive experiment and SVG plotter (jobs=$BUILD_JOBS)..."
cmake --build "$BUILD_DIR" --target adaptive_experiment plot_results --parallel "$BUILD_JOBS"

echo "[3/4] Compiling core benchmark..."
c++ -std=c++17 -O2 \
    -I"$ROOT_DIR/include" \
    "$ROOT_DIR/scripts/bench_core.cpp" \
    -o "$BUILD_DIR/bench_core"

echo "[4/4] Running experiments..."
echo "Running adaptive experiment..."
(cd "$ROOT_DIR" && "$BUILD_DIR/adaptive_experiment") \
    | tee "$RESULT_DIR/adaptive_experiment.txt"

echo "Generating SVG charts from results/adaptive_experiment.csv..."
(cd "$ROOT_DIR" && "$BUILD_DIR/plot_results")

echo "Running core benchmark (repeats=$REPEATS)..."
"$BUILD_DIR/bench_core" "$REPEATS" \
    | tee "$RESULT_DIR/bench_core.txt"

echo
echo "======================================"
echo "Experiments completed successfully."
echo "Generated/overwritten files:"
echo "  results/adaptive_experiment.txt"
echo "  results/adaptive_experiment.csv"
echo "  results/bench_core.txt"
echo "  docs/report/charts/*.svg"
echo "======================================"
