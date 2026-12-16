import csv
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

base = Path("FPGA/zcu102_prep")
out = base / "outputs"
out.mkdir(parents=True, exist_ok=True)

with (out / "01_zcu102_phase_matrix.csv").open("w", newline="", encoding="utf-8") as f:
    w = csv.writer(f)
    w.writerow(["Phase", "Submode", "Target_Engine", "Source_Path", "Board_Action"])
    w.writerow(["Phase_2_Prep", "Laptop_Sync_And_Staging", "Windows_PowerShell", "FPGA/zcu102_prep/", "Stage scripts, 5 CSVs, pie plot, push to GitHub"])
    w.writerow(["Phase_3A_Standalone", "ARM_Cortex_A53", "PS_CPU_Q16", "FPGA/01_standalone_engines/ps_arm_cpu/ps_arm_kf_engine.hpp", "Compile and run 1-thread vs 4-thread Q16 KF"])
    w.writerow(["Phase_3A_Standalone", "PS_Mali400_GPU", "PS_GPU_OpenCL", "FPGA/01_standalone_engines/ps_mali_gpu/mali400_kf_kernel.cl", "Run Mali-400 MP2 OpenCL/compute kernel"])
    w.writerow(["Phase_3A_Standalone", "PL_FPGA_RTL", "ZCU102_PL", "FPGA/01_standalone_engines/pl_fpga_rtl/rtl/zcu102_lkf_ekf_accel_top.v", "Synthesize/implement in Vivado & load bitstream"])
    w.writerow(["Phase_3B_Dual", "CPU_GPU_PS_Hetero", "PS_CPU_Plus_GPU", "FPGA/02_dual_heterogeneous/cpu_gpu/ps_cpu_mali_partitioner.hpp", "Benchmark ARM A53 + Mali-400 co-execution"])
    w.writerow(["Phase_3B_Dual", "CPU_FPGA_AXI_DMA", "PS_CPU_Plus_PL", "FPGA/02_dual_heterogeneous/cpu_fpga/axi_dma_pl_driver.hpp", "Benchmark AXI-DMA transfer + PL offload"])
    w.writerow(["Phase_3B_Dual", "GPU_FPGA_Pipeline", "PS_GPU_Plus_PL", "FPGA/02_dual_heterogeneous/gpu_fpga/mali_fpga_pipeline.hpp", "Benchmark Mali-400 + PL pipeline"])
    w.writerow(["Phase_3C_Adaptive", "Tri_Engine_Scheduler", "PS_CPU_GPU_PL", "FPGA/03_tri_engine_adaptive/tri_engine_adaptive_scheduler.hpp", "Run full sweep & generate FPGA/FPGA_result/"])

with (out / "02_function_migration_map.csv").open("w", newline="", encoding="utf-8") as f:
    w = csv.writer(f)
    w.writerow(["Function_Area", "Laptop_CPU_GPU_Pattern", "ZCU102_Target_Pattern", "Notes"])
    w.writerow(["State_Representation", "Floating-point NumPy/C++ arrays", "Fixed-point Q16.16 (int32_t) + RTL ports", "Matches zcu102_hw_runner.cpp and Verilog core"])
    w.writerow(["Batch_Execution", "Host threads / desktop GPU kernels", "OpenMP on ARM A53 + Mali-400 + AXI-DMA to PL", "Chunked DMA ring buffer prevents DDR4 exhaustion at N=100M"])
    w.writerow(["Telemetry_And_Plots", "Desktop benchmark plots", "Live zcu102_live_workload_telemetry.csv", "run_zcu102_fpga_suite.py requires real board CSV"])

with (out / "03_five_csv_deliverables.csv").open("w", newline="", encoding="utf-8") as f:
    w = csv.writer(f)
    w.writerow(["CSV_Index", "File_Name", "Purpose", "Producer_Script"])
    w.writerow(["1", "01_zcu102_phase_matrix.csv", "Tracks phases, 7 engines, and repo paths", "FPGA/zcu102_prep/build_zcu102_prep.py"])
    w.writerow(["2", "02_function_migration_map.csv", "Maps desktop functions to ZCU102 Q16/DMA/RTL", "FPGA/zcu102_prep/build_zcu102_prep.py"])
    w.writerow(["3", "03_five_csv_deliverables.csv", "Documents the 5 prep CSV outputs and owners", "FPGA/zcu102_prep/build_zcu102_prep.py"])
    w.writerow(["4", "04_board_execution_checklist.csv", "Step-by-step lab runbook on ZCU102", "FPGA/zcu102_prep/build_zcu102_prep.py"])
    w.writerow(["5", "05_workload_tiers.csv", "Small, medium, and large N sweep tiers", "FPGA/zcu102_prep/build_zcu102_prep.py"])

with (out / "04_board_execution_checklist.csv").open("w", newline="", encoding="utf-8") as f:
    w = csv.writer(f)
    w.writerow(["Step_Order", "Task", "Command_Or_Target", "Expected_Output"])
    w.writerow(["1", "Pull latest repo on university machine", "git pull origin main", "Latest FPGA/ and zcu102_prep/ files present"])
    w.writerow(["2", "Synthesize RTL & schematic in Vivado", "vivado -mode batch -source FPGA/vivado_projects/synth_and_schematic.tcl", "zcu102_rtl_dataflow_schematic.pdf + utilization/timing/power .rpt"])
    w.writerow(["3", "Build & run ZCU102 C++ runner", "g++ -O3 -fopenmp -std=c++17 FPGA/zcu102_hw_runner.cpp -o FPGA/zcu102_hw_runner && ./FPGA/zcu102_hw_runner", "FPGA/FPGA_result/raw_board_logs/zcu102_live_workload_telemetry.csv"])
    w.writerow(["4", "Generate 18 real tables & plots", "./FPGA/run_all_fpga_benchmarks.sh", "All 18 CSVs and IEEE plots in FPGA/FPGA_result/csv/ and plots/"])

workloads = [
    32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768, 65536,
    131072, 262144, 524288, 1000000, 2500000, 5000000, 10000000, 25000000,
    50000000, 100000000
]
with (out / "05_workload_tiers.csv").open("w", newline="", encoding="utf-8") as f:
    w = csv.writer(f)
    w.writerow(["Index", "Workload_N", "Tier"])
    for idx, n in enumerate(workloads, start=1):
        tier = "Small (<=4096)" if n <= 4096 else ("Medium (<=1M)" if n <= 1000000 else "Large (>1M)")
        w.writerow([idx, n, tier])

tiers = ["Small (<=4096)", "Medium (<=1M)", "Large (>1M)"]
counts = [
    sum(1 for n in workloads if n <= 4096),
    sum(1 for n in workloads if 4096 < n <= 1000000),
    sum(1 for n in workloads if n > 1000000),
]
plt.figure(figsize=(6.5, 5.0), dpi=200)
plt.pie(counts, labels=tiers, autopct="%1.1f%%", startangle=140)
plt.title("ZCU102 Benchmark Workload Tiers (22 Sweep Points)")
plt.tight_layout()
plt.savefig(out / "pie_zcu102_workload_tiers.png")
plt.close()

phases = ["Phase 2 Prep", "Phase 3A PS-CPU", "Phase 3A PL-RTL", "Phase 3B DMA", "Phase 3C Tri-Eng"]
plt.figure(figsize=(8.0, 4.2), dpi=200)
plt.bar(phases, [1, 1, 1, 1, 1])
plt.ylabel("Readiness Stage")
plt.title("ZCU102 Execution Stages in Repository")
plt.xticks(rotation=15, ha="right")
plt.tight_layout()
plt.savefig(out / "fig_zcu102_stages_overview.png")
plt.close()

print("Generated 5 CSVs and 2 plots in", out)
