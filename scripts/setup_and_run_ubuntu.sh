#!/usr/bin/env bash
set -euo pipefail

echo "=== LKF-EKF Ubuntu Dependency Check & Full Showcase Build ==="
if command -v apt-get >/dev/null 2>&1; then
    echo "Installing build-essential, cmake, libomp-dev, python3-matplotlib, python3-pandas (sudo may prompt)..."
    sudo apt-get update -qq
    sudo apt-get install -y build-essential cmake libomp-dev python3 python3-numpy python3-pandas python3-matplotlib
fi

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure

mkdir -p benchmarks/results/processed
./build/run_all_benchmarks benchmarks/results/processed/full_comparison_results.csv
echo "=== Completed! CSV saved at benchmarks/results/processed/full_comparison_results.csv ==="