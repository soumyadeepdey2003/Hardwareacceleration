#!/usr/bin/env bash

set -Eeuo pipefail

ROOT="$(git rev-parse --show-toplevel)"
cd "$ROOT"

OUTPUT="results/system/system_information.txt"

mkdir -p results/system

{
    echo "LKF/EKF EXPERIMENTAL SYSTEM INFORMATION"
    echo "========================================"

    echo
    echo "Timestamp:"
    date -Is

    echo
    echo "Hostname:"
    hostname

    echo
    echo "Operating system:"
    uname -a

    echo
    echo "CPU information:"
    lscpu

    echo
    echo "Memory information:"
    free -h

    echo
    echo "Compiler:"
    g++ --version

    echo
    echo "CMake:"
    if command -v cmake >/dev/null 2>&1; then
        cmake --version
    else
        echo "Not installed"
    fi

    echo
    echo "NVIDIA GPU:"
    if command -v nvidia-smi >/dev/null 2>&1; then
        nvidia-smi
    else
        echo "NVIDIA utility unavailable"
    fi

    echo
    echo "CUDA compiler:"
    if command -v nvcc >/dev/null 2>&1; then
        nvcc --version
    else
        echo "NVCC unavailable"
    fi

    echo
    echo "Git commit:"
    git rev-parse HEAD

    echo
    echo "Git branch:"
    git branch --show-current

} > "$OUTPUT"

echo "[CREATED] $OUTPUT"
