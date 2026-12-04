#!/usr/bin/env bash

set -Eeuo pipefail

ROOT="$(git rev-parse --show-toplevel)"
cd "$ROOT"

BUILD="build/original_lkf"
mkdir -p "$BUILD"

CXX="${CXX:-g++}"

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

echo "===== ORIGINAL LKF LINUX VALIDATION ====="

echo "Compiler:"
"$CXX" --version | head -n 1

build_and_run() {
    local name="$1"
    local test_source="$2"
    shift 2

    local executable="$BUILD/$name"

    echo
    echo "========== BUILD: $name =========="

    "$CXX" "${FLAGS[@]}" "$@" "$test_source" \
        -o "$executable"

    echo
    echo "========== RUN: $name =========="

    "$executable"

    echo "[PASSED] $name"
}

build_and_run \
    operation_dag_runtime_validation \
    tests/common/operation_dag_runtime_validation.cpp \
    src/common/operation_dag.cpp

build_and_run \
    original_lkf_validation \
    tests/lkf/original_lkf_validation.cpp \
    "${COMMON[@]}"

build_and_run \
    original_lkf_edge_cases \
    tests/lkf/original_lkf_edge_cases.cpp \
    "${COMMON[@]}"

echo
echo "=============================================="
echo "ALL ORIGINAL LKF LINUX VALIDATION TESTS PASSED"
echo "=============================================="
