#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

g++ -O3 -fopenmp -std=c++17 FPGA/Stage1_Pure_PL_FPGA/stage1_pl_runner.cpp -o FPGA/Stage1_Pure_PL_FPGA/stage1_pl_runner
g++ -O3 -fopenmp -std=c++17 FPGA/Stage2_SoC_Hetero_Permutations/stage2_permutations_runner.cpp -o FPGA/Stage2_SoC_Hetero_Permutations/stage2_permutations_runner
g++ -O3 -fopenmp -std=c++17 FPGA/Stage3_Adaptive_Hetero_Proof/stage3_master_proof_runner.cpp -o FPGA/Stage3_Adaptive_Hetero_Proof/stage3_master_proof_runner

./FPGA/Stage1_Pure_PL_FPGA/stage1_pl_runner
./FPGA/Stage2_SoC_Hetero_Permutations/stage2_permutations_runner
./FPGA/Stage3_Adaptive_Hetero_Proof/stage3_master_proof_runner

PY_BIN=".venv/bin/python"
[ -x "$PY_BIN" ] || PY_BIN="python3"
"$PY_BIN" FPGA/Stage3_Adaptive_Hetero_Proof/generate_all_stage_csvs_and_plots.py
echo "All Stage 1, Stage 2, and Stage 3 real CSV tables and IEEE plots generated in $(pwd)/FPGA/FPGA_result/"
