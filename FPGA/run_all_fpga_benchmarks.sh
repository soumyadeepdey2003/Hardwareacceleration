#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
g++ -O3 -fopenmp -std=c++17 FPGA/zcu102_hw_runner.cpp -o FPGA/zcu102_hw_runner
g++ -O3 -fopenmp -std=c++17 FPGA/zcu102_sequence_accuracy.cpp -o FPGA/zcu102_sequence_accuracy
./FPGA/zcu102_hw_runner
./FPGA/zcu102_sequence_accuracy
PY_BIN=".venv/bin/python"
[ -x "$PY_BIN" ] || PY_BIN="python3"
"$PY_BIN" FPGA/run_zcu102_fpga_suite.py "$@"
echo "All real ZCU102 CSV tables and plots generated in $(pwd)/FPGA/FPGA_result/"
