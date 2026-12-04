#!/usr/bin/env bash

set -Eeuo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT"

echo "================================================="
echo "ORIGINAL LKF CPU VALIDATION AND BENCHMARK"
echo "================================================="

mkdir -p build/batch11 benchmarks/results/raw

command -v g++ >/dev/null || {
    echo "[ERROR] g++ is not installed."
    exit 1
}

echo
echo "[1/6] Hardware information"

bash scripts/benchmark/collect_hardware_info.sh

echo
echo "[2/6] Checking source files"

REQUIRED=(
    include/lkf/lkf_original.hpp
    src/common/operation_dag.cpp
    src/lkf/original/cpu/lkf_original_cpu_sequential.cpp
    src/lkf/original/cpu/lkf_original_cpu_parallel.cpp
    tests/lkf/original_lkf_validation.cpp
    benchmarks/lkf/original_lkf_benchmark.cpp
)

for FILE in "${REQUIRED[@]}"; do
    if [[ ! -s "$FILE" ]]; then
        echo "[ERROR] Missing or empty source: $FILE"
        exit 1
    fi
    echo "[OK] $FILE"
done

FLAGS=(
    -std=c++17
    -O2
    -Wall
    -Wextra
    -Wpedantic
    -pthread
    -Iinclude
    -I.
)

COMMON=(
    src/common/operation_dag.cpp
    src/lkf/original/cpu/lkf_original_cpu_sequential.cpp
    src/lkf/original/cpu/lkf_original_cpu_parallel.cpp
)

# ------------------------------------------------------
# Numerical validation
# ------------------------------------------------------

echo
echo "[3/6] Compiling numerical validation"

g++ "${FLAGS[@]}" \
    "${COMMON[@]}" \
    tests/lkf/original_lkf_validation.cpp \
    -o build/batch11/original_lkf_validation

echo
echo "[4/6] Running numerical validation"

./build/batch11/original_lkf_validation

# ------------------------------------------------------
# Benchmark compilation
# ------------------------------------------------------

echo
echo "[5/6] Compiling original LKF benchmark"

g++ "${FLAGS[@]}" \
    "${COMMON[@]}" \
    benchmarks/lkf/original_lkf_benchmark.cpp \
    -o build/batch11/original_lkf_benchmark

# ------------------------------------------------------
# Execute and preserve console evidence
# ------------------------------------------------------

echo
echo "[6/6] Running original LKF benchmark"

LOG="benchmarks/results/raw/original_lkf_cpu_console.log"

set +e
./build/batch11/original_lkf_benchmark 2>&1 | tee "$LOG"
STATUS=${PIPESTATUS[0]}
set -e

if [[ "$STATUS" -ne 0 ]]; then
    echo "[ERROR] Benchmark failed."
    exit "$STATUS"
fi

echo
echo "================================================="
echo "BATCH 11 BUILD AND EXECUTION COMPLETED"
echo "================================================="
echo "Validation: PASSED"
echo "Benchmark log: $LOG"
echo
echo "IMPORTANT:"
echo "Console output has been preserved."
echo "CSV generation requires the benchmark's actual output"
echo "format to be verified before converting measurements."
