#!/usr/bin/env bash

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

APP="./build/chameleon"
RESULT_DIR="results"

mkdir -p "$RESULT_DIR"

if [[ ! -x "$APP" ]]; then
    echo "Error: ChameleonCache executable not found."
    echo "Run: cmake --build build -j4"
    exit 1
fi

OUTPUT="$RESULT_DIR/workload_results.txt"

echo "ChameleonCache Workload Experiments" > "$OUTPUT"
echo "Date: $(date)" >> "$OUTPUT"
echo "===================================" >> "$OUTPUT"

run_experiment() {
    local policy="$1"
    local workload="$2"
    local commands="$3"

    echo "" >> "$OUTPUT"
    echo "Policy: $policy | Workload: $workload" >> "$OUTPUT"
    echo "-----------------------------------" >> "$OUTPUT"

    {
        printf "CREATE 100 %s\n" "$policy"
        printf "SEED 42\n"
        printf "%s\n" "$commands" "EXIT"
    } | "$APP" >> "$OUTPUT"
}

for policy in FIFO LRU LFU; do
    run_experiment "$policy" "HOTSET" "GENERATE HOTSET-WRITES 10000 20 100"
    run_experiment "$policy" "SCAN" "GENERATE SCAN-WRITES 10000 10"
    run_experiment "$policy" "CHANGING" "GENERATE CHANGING-WRITES 10000 20 1000 100"
done

echo "" >> "$OUTPUT"
echo "===================================" >> "$OUTPUT"
echo "All experiments completed." >> "$OUTPUT"

echo "" >> "$OUTPUT"
echo "Policy Comparison on Sample Workload" >> "$OUTPUT"
echo "-----------------------------------" >> "$OUTPUT"

printf "CREATE 2 FIFO\nCOMPARE workloads/sample.txt\nEXIT\n" |
    "$APP" >> "$OUTPUT"

echo "" >> "$OUTPUT"
echo "Policy Comparison on Custom Workload" >> "$OUTPUT"
echo "-----------------------------------" >> "$OUTPUT"

printf "CREATE 3 FIFO\nCOMPARE workloads/policy_test.txt\nEXIT\n" |
    "$APP" >> "$OUTPUT"

echo "Experiments completed successfully."
echo "Results saved in: $OUTPUT"