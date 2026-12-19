#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

g++ -O3 -fopenmp -std=c++17 FPGA/Stage1_Pure_PL_FPGA/stage1_pl_dataline_bench.cpp -o FPGA/Stage1_Pure_PL_FPGA/stage1_pl_dataline_bench
g++ -O3 -fopenmp -std=c++17 FPGA/Stage2_SoC_Hetero_Permutations/stage2_all_permutations_bench.cpp -o FPGA/Stage2_SoC_Hetero_Permutations/stage2_all_permutations_bench
g++ -O3 -fopenmp -std=c++17 FPGA/Stage3_Adaptive_Hetero_Proof/stage3_adaptive_master_bench.cpp -o FPGA/Stage3_Adaptive_Hetero_Proof/stage3_adaptive_master_bench
g++ -O3 -fopenmp -std=c++17 FPGA/Stage3_Adaptive_Hetero_Proof/05_sequence_accuracy_eval/zcu102_dataset_accuracy_bench.cpp -o FPGA/Stage3_Adaptive_Hetero_Proof/05_sequence_accuracy_eval/zcu102_dataset_accuracy_bench

./FPGA/Stage1_Pure_PL_FPGA/stage1_pl_dataline_bench
./FPGA/Stage2_SoC_Hetero_Permutations/stage2_all_permutations_bench
./FPGA/Stage3_Adaptive_Hetero_Proof/stage3_adaptive_master_bench
./FPGA/Stage3_Adaptive_Hetero_Proof/05_sequence_accuracy_eval/zcu102_dataset_accuracy_bench

PY_BIN=".venv/bin/python"
[ -x "$PY_BIN" ] || PY_BIN="python3"
"$PY_BIN" FPGA/Stage3_Adaptive_Hetero_Proof/generate_stage1_plots_csv.py
"$PY_BIN" FPGA/Stage3_Adaptive_Hetero_Proof/generate_stage2_plots_csv.py
"$PY_BIN" FPGA/Stage3_Adaptive_Hetero_Proof/generate_stage3_master_proof.py
echo "All Stage 1, Stage 2, and Stage 3 real-telemetry CSVs (table01..table18) and IEEE plots generated!"
