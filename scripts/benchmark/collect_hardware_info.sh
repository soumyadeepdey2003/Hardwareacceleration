#!/usr/bin/env bash
set -euo pipefail

OUTPUT="${1:-benchmarks/results/analysis/hardware_info.txt}"
mkdir -p "$(dirname "$OUTPUT")"

{
    echo "===== HARDWARE CONFIGURATION ====="
    date --iso-8601=seconds
    echo
    echo "===== CPU ====="
    lscpu
    echo
    echo "===== MEMORY ====="
    free -h
    echo
    echo "===== COMPILER ====="
    g++ --version
    echo
    echo "===== CMAKE ====="
    cmake --version 2>/dev/null || true
    echo
    echo "===== CUDA ====="
    nvcc --version 2>/dev/null || true
    echo
    echo "===== NVIDIA GPU ====="
    nvidia-smi 2>/dev/null || true
    echo
    echo "===== OS ====="
    uname -a
    cat /etc/os-release
} > "$OUTPUT"

echo "[CREATED] $OUTPUT"
