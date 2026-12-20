#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

echo "=== [1/5] Checking Toolchain ==="
command -v g++ >/dev/null || { echo "ERROR: g++ not found. Run: sudo apt install -y g++"; exit 1; }
command -v python3 >/dev/null || { echo "ERROR: python3 not found."; exit 1; }
python3 -c "import matplotlib" 2>/dev/null || { echo "Installing python3-matplotlib..."; sudo apt-get install -y python3-matplotlib python3-numpy || true; }

echo "=== [2/5] Compiling All 4 Phase 3 C++ Runners ==="
g++ -O3 -fopenmp -std=c++17 FPGA/Stage1_Pure_PL_FPGA/stage1_pl_dataline_bench.cpp -o FPGA/Stage1_Pure_PL_FPGA/stage1_pl_dataline_bench
g++ -O3 -fopenmp -std=c++17 FPGA/Stage2_SoC_Hetero_Permutations/stage2_all_permutations_bench.cpp -o FPGA/Stage2_SoC_Hetero_Permutations/stage2_all_permutations_bench
g++ -O3 -fopenmp -std=c++17 FPGA/Stage3_Adaptive_Hetero_Proof/stage3_adaptive_master_bench.cpp -o FPGA/Stage3_Adaptive_Hetero_Proof/stage3_adaptive_master_bench
g++ -O3 -fopenmp -std=c++17 FPGA/Stage3_Adaptive_Hetero_Proof/05_sequence_accuracy_eval/zcu102_dataset_accuracy_bench.cpp -o FPGA/Stage3_Adaptive_Hetero_Proof/05_sequence_accuracy_eval/zcu102_dataset_accuracy_bench

echo "=== [3/5] Running Stage 1 (PL-FPGA), Stage 2 (CPU+FPGA/Permutations), Stage 3 (Adaptive Tri-Engine + Accuracy) ==="
./FPGA/Stage1_Pure_PL_FPGA/stage1_pl_dataline_bench
./FPGA/Stage2_SoC_Hetero_Permutations/stage2_all_permutations_bench
./FPGA/Stage3_Adaptive_Hetero_Proof/stage3_adaptive_master_bench
./FPGA/Stage3_Adaptive_Hetero_Proof/05_sequence_accuracy_eval/zcu102_dataset_accuracy_bench

echo "=== [4/5] Generating All CSV Tables (table01..table18) & IEEE Plots ==="
python3 FPGA/Stage3_Adaptive_Hetero_Proof/generate_stage1_plots_csv.py
python3 FPGA/Stage3_Adaptive_Hetero_Proof/generate_stage2_plots_csv.py
python3 FPGA/Stage3_Adaptive_Hetero_Proof/generate_stage3_master_proof.py

echo "=== [5/5] Summary of Generated Outputs ==="
echo "CSV files  : $(find FPGA/FPGA_result/csv -name '*.csv' | wc -l)"
echo "Plot PNGs  : $(find FPGA/FPGA_result/plots -name '*.png' | wc -l)"
echo "Raw logs   : $(find FPGA/FPGA_result/raw_board_logs -name '*.csv' | wc -l)"
echo "DONE! All 3 Phase 3 stages completed."
