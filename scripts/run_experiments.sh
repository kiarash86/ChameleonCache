#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build"
RESULT_DIR="$ROOT_DIR/results"

REPEATS="${1:-5}"

mkdir -p "$RESULT_DIR"

echo "======================================"
echo "       ChameleonCache Experiments"
echo "======================================"

echo "[1/4] Configuring project..."
cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DCHAM_BUILD_TESTS=ON

echo "[2/4] Building adaptive experiment..."
cmake --build "$BUILD_DIR" --target adaptive_experiment plot_results -j
echo "[3/4] Compiling core benchmark..."
g++ -std=c++17 -O2 \
    -I"$ROOT_DIR/include" \
    "$ROOT_DIR/scripts/bench_core.cpp" \
    -o "$BUILD_DIR/bench_core"

echo "[4/4] Running experiments..."

echo "Running adaptive experiment..."
(cd "$ROOT_DIR" && "$BUILD_DIR/adaptive_experiment") \
    | tee "$RESULT_DIR/adaptive_experiment.txt"

echo "Generating SVG charts..."
(cd "$ROOT_DIR" && "$BUILD_DIR/plot_results")

echo "Running core benchmark (repeats=$REPEATS)..."
"$BUILD_DIR/bench_core" "$REPEATS" \
    | tee "$RESULT_DIR/bench_core.txt"

echo
echo "======================================"
echo "Experiments completed successfully."
echo "Results saved in: results/"
echo "======================================"
