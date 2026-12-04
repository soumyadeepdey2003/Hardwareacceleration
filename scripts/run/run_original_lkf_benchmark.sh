#!/usr/bin/env bash

set -Eeuo pipefail

ROOT="$(git rev-parse --show-toplevel)"
cd "$ROOT"

CXX="${CXX:-g++}"

BUILD="build/original_lkf"
RESULTS="benchmarks/results"

mkdir -p "$BUILD" "$RESULTS"

WORKERS="${WORKERS:-4}"
REPETITIONS="${REPETITIONS:-9}"
MAX_TRACKS="${MAX_TRACKS:-8}"

CSV="$RESULTS/original_lkf_cpu_benchmark.csv"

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

SOURCES=(
    src/common/operation_dag.cpp
    src/lkf/original/cpu/lkf_original_cpu_sequential.cpp
    src/lkf/original/cpu/lkf_original_cpu_parallel.cpp
    benchmarks/lkf/original_lkf_benchmark.cpp
)

EXECUTABLE="$BUILD/original_lkf_benchmark"

echo "===== BUILDING ORIGINAL LKF BENCHMARK ====="

"$CXX" "${FLAGS[@]}" "${SOURCES[@]}" \
    -o "$EXECUTABLE"

echo "[BUILD PASSED]"

echo
echo "===== RUNNING ORIGINAL LKF BENCHMARK ====="

"$EXECUTABLE" \
    --workers "$WORKERS" \
    --repetitions "$REPETITIONS" \
    --max-tracks "$MAX_TRACKS" \
    --csv "$CSV"

echo
echo "CSV OUTPUT:"
echo "$CSV"

echo
echo "===== BENCHMARK BUILD AND EXECUTION COMPLETE ====="
