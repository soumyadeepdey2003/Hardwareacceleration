import os
import pandas as pd
import numpy as np
import matplotlib.pyplot as plt

RAW_DIR = "FPGA/FPGA_result/raw_board_logs"
CSV_OUT = "FPGA/FPGA_result/csv/phase1_style_tables"

P1_DIR = "FPGA/FPGA_result/plots/phase1_style_stage1"
P2_DIR = "FPGA/FPGA_result/plots/phase1_style_stage2"
P3_DIR = "FPGA/FPGA_result/plots/phase1_style_stage3"
PA_DIR = "FPGA/FPGA_result/plots/phase1_style_accuracy"

for d in [CSV_OUT, P1_DIR, P2_DIR, P3_DIR, PA_DIR]:
    os.makedirs(d, exist_ok=True)

plt.rcParams.update({
    "figure.dpi": 180,
    "font.size": 9.5,
    "axes.titlesize": 11,
    "axes.labelsize": 10,
    "legend.fontsize": 8,
    "axes.grid": True,
    "grid.alpha": 0.3,
    "savefig.bbox": "tight"
})

plot_count = 0
csv_count = 0

def print_banner(title):
    print("\n" + "=" * 95)
    print(f" {title}")
    print("=" * 95)

def save_plot(path):
    global plot_count
    plt.savefig(path)
    plt.close()
    plot_count += 1

def save_csv(df, name):
    global csv_count
    out_path = os.path.join(CSV_OUT, name)
    df.to_csv(out_path, index=False)
    csv_count += 1
    return out_path

# ------------------------------------------------------------------------------
# 1. STAGE 1: PURE PL-FPGA DATA-LINE SWEEP (32 / 64 / 128 / 256-bit)
# ------------------------------------------------------------------------------
s1_path = os.path.join(RAW_DIR, "stage1_pl_dataline_telemetry.csv")
df1 = pd.read_csv(s1_path)

s1_summary = df1.groupby(["Filter", "DataLine_Bits", "Lanes"], as_index=False).agg(
    Max_Bandwidth_GBs=("Bandwidth_GBs", "max"),
    Max_Throughput_Mobj_s=("Throughput_Mobj_s", "max"),
    Mean_Speedup=("Speedup_vs_OrigPL", "mean"),
    Peak_Speedup=("Speedup_vs_OrigPL", "max"),
    Min_Total_ms=("Upg_PL_Total_ms", "min"),
    Max_Total_ms=("Upg_PL_Total_ms", "max"),
)
save_csv(s1_summary, "p3_table01_stage1_dataline_summary.csv")
print_banner("STAGE 1 SUMMARY: PURE PL-FPGA DATA-LINE SWEEP (ZCU102 LIVE)")
print(s1_summary.to_string(index=False))

for filt in df1["Filter"].unique():
    sub = df1[df1["Filter"] == filt]

    # Latency crossover: Orig_PL vs Upg_PL_Total across bitwidths
    plt.figure(figsize=(8.2, 4.8))
    for bits in sorted(sub["DataLine_Bits"].unique()):
        b = sub[sub["DataLine_Bits"] == bits].sort_values("Workload")
        plt.plot(b["Workload"], b["Upg_PL_Total_ms"], marker="o", linewidth=1.8, label=f"Upg PL {bits}-bit")
    b0 = sub[sub["DataLine_Bits"] == sorted(sub["DataLine_Bits"].unique())[0]].sort_values("Workload")
    plt.plot(b0["Workload"], b0["Orig_PL_ms"], linestyle="--", color="black", marker="x", label="Orig PL Baseline")
    plt.xscale("log", base=2)
    plt.yscale("log")
    plt.xlabel("Workload (Objects)")
    plt.ylabel("Latency (ms, log scale)")
    plt.title(f"Stage 1 PL-FPGA Latency Scaling — {filt}")
    plt.legend()
    save_plot(os.path.join(P1_DIR, f"s1_{filt.lower()}_latency_scaling.png"))

    # Bandwidth scaling
    plt.figure(figsize=(8.2, 4.8))
    for bits in sorted(sub["DataLine_Bits"].unique()):
        b = sub[sub["DataLine_Bits"] == bits].sort_values("Workload")
        plt.plot(b["Workload"], b["Bandwidth_GBs"], marker="s", linewidth=1.8, label=f"{bits}-bit ({int(b['Lanes'].iloc[0])} lanes)")
    plt.xscale("log", base=2)
    plt.xlabel("Workload (Objects)")
    plt.ylabel("Effective Bandwidth (GB/s)")
    plt.title(f"Stage 1 AXI-Stream Bandwidth — {filt}")
    plt.legend()
    save_plot(os.path.join(P1_DIR, f"s1_{filt.lower()}_bandwidth_gbps.png"))

    # Throughput scaling
    plt.figure(figsize=(8.2, 4.8))
    for bits in sorted(sub["DataLine_Bits"].unique()):
        b = sub[sub["DataLine_Bits"] == bits].sort_values("Workload")
        plt.plot(b["Workload"], b["Throughput_Mobj_s"], marker="^", linewidth=1.8, label=f"{bits}-bit")
    plt.xscale("log", base=2)
    plt.xlabel("Workload (Objects)")
    plt.ylabel("Throughput (Mobj/s)")
    plt.title(f"Stage 1 PL Throughput — {filt}")
    plt.legend()
    save_plot(os.path.join(P1_DIR, f"s1_{filt.lower()}_throughput_mobj.png"))

    # Speedup vs Orig PL
    plt.figure(figsize=(8.2, 4.8))
    for bits in sorted(sub["DataLine_Bits"].unique()):
        b = sub[sub["DataLine_Bits"] == bits].sort_values("Workload")
        plt.plot(b["Workload"], b["Speedup_vs_OrigPL"], marker="d", linewidth=1.8, label=f"{bits}-bit")
    plt.axhline(1.0, color="gray", linestyle="--", linewidth=1)
    plt.xscale("log", base=2)
    plt.xlabel("Workload (Objects)")
    plt.ylabel("Speedup vs Original PL (x)")
    plt.title(f"Stage 1 Speedup Curve — {filt}")
    plt.legend()
    save_plot(os.path.join(P1_DIR, f"s1_{filt.lower()}_speedup_vs_orig.png"))

# ------------------------------------------------------------------------------
# 2. STAGE 2: SoC HETEROGENEOUS PERMUTATIONS
# ------------------------------------------------------------------------------
s2_path = os.path.join(RAW_DIR, "stage2_permutations_telemetry.csv")
df2 = pd.read_csv(s2_path)
s2_engines = ["CPU_Seq_ms", "CPU_Par4_ms", "PS_GPU_ms", "PL_FPGA_128b_ms",
              "Fixed_CPU_GPU_ms", "Fixed_CPU_FPGA_ms", "Fixed_GPU_FPGA_ms"]

s2_summary = df2.groupby(["Filter", "Variant"], as_index=False)[s2_engines].mean()
save_csv(s2_summary, "p3_table02_stage2_permutations_mean_ms.csv")
print_banner("STAGE 2 SUMMARY: MEAN LATENCY (ms) ACROSS ALL PERMUTATIONS")
print(s2_summary.to_string(index=False))

for filt in df2["Filter"].unique():
    for var in df2["Variant"].unique():
        sub = df2[(df2["Filter"] == filt) & (df2["Variant"] == var)].sort_values("Workload")
        if sub.empty:
            continue

        # Multi-series crossover curve
        plt.figure(figsize=(8.6, 5.0))
        for col in s2_engines:
            label = col.replace("_ms", "").replace("_", " ")
            plt.plot(sub["Workload"], sub[col], marker="o", markersize=4, linewidth=1.6, label=label)
        plt.xscale("log", base=2)
        plt.yscale("log")
        plt.xlabel("Workload (Objects)")
        plt.ylabel("Latency (ms, log scale)")
        plt.title(f"Stage 2 Crossover — {filt} ({var.replace('_', ' ')})")
        plt.legend(ncol=2)
        save_plot(os.path.join(P2_DIR, f"s2_{filt.lower()}_{var.lower()}_crossover.png"))

        # Mean speedup bar chart vs CPU_Seq
        base_ms = sub["CPU_Seq_ms"].mean()
        speedups = [base_ms / sub[c].mean() for c in s2_engines]
        labels = [c.replace("_ms", "").replace("_", "\n") for c in s2_engines]
        plt.figure(figsize=(8.2, 4.6))
        bars = plt.bar(labels, speedups, color="#2b6cb0", edgecolor="black", alpha=0.88)
        plt.axhline(1.0, color="red", linestyle="--", linewidth=1)
        for bar, val in zip(bars, speedups):
            plt.text(bar.get_x() + bar.get_width()/2, val + 0.03, f"{val:.2f}x", ha="center", va="bottom", fontsize=8)
        plt.ylabel("Mean Speedup vs CPU Seq (x)")
        plt.title(f"Stage 2 Mean Speedup — {filt} ({var.replace('_', ' ')})")
        save_plot(os.path.join(P2_DIR, f"s2_{filt.lower()}_{var.lower()}_speedup_bar.png"))

# ------------------------------------------------------------------------------
# 3. STAGE 3: ADAPTIVE TRI-ENGINE MASTER PROOF + WEIGHTS + ENERGY
# ------------------------------------------------------------------------------
s3_path = os.path.join(RAW_DIR, "stage3_master_proof_telemetry.csv")
df3 = pd.read_csv(s3_path)

s3_summary = df3.groupby(["Filter", "Variant"], as_index=False).agg(
    Mean_CPU_Seq_ms=("CPU_Seq_ms", "mean"),
    Mean_PL_FPGA_ms=("PL_FPGA_ms", "mean"),
    Mean_Adapt_CPU_FPGA_ms=("Adapt_CPU_FPGA_ms", "mean"),
    Mean_Adapt_Tri_ms=("Adapt_Tri_CPU_GPU_FPGA_ms", "mean"),
    Mean_Energy_mJ=("Energy_mJ", "mean"),
)
s3_summary["Tri_Speedup_vs_CPU_Seq"] = s3_summary["Mean_CPU_Seq_ms"] / s3_summary["Mean_Adapt_Tri_ms"]
save_csv(s3_summary, "p3_table03_stage3_master_proof_summary.csv")
print_banner("STAGE 3 SUMMARY: ADAPTIVE TRI-ENGINE MASTER PROOF & ENERGY")
print(s3_summary.to_string(index=False))

backend_counts = df3["Active_Backend"].value_counts().reset_index()
backend_counts.columns = ["Active_Backend", "Count"]
backend_counts["Share_%"] = 100.0 * backend_counts["Count"] / len(df3)
save_csv(backend_counts, "p3_table04_stage3_active_backend_share.csv")
print_banner("STAGE 3 ACTIVE BACKEND DISTRIBUTION")
print(backend_counts.to_string(index=False))

for filt in df3["Filter"].unique():
    for var in df3["Variant"].unique():
        sub = df3[(df3["Filter"] == filt) & (df3["Variant"] == var)].sort_values("Workload")
        if sub.empty:
            continue

        # Adaptive weight schedule (stacked area)
        plt.figure(figsize=(8.2, 4.5))
        plt.stackplot(
            sub["Workload"],
            sub["W_CPU"], sub["W_GPU"], sub["W_FPGA"],
            labels=["W_CPU (PS)", "W_GPU (Mali)", "W_FPGA (PL)"],
            alpha=0.85
        )
        plt.xscale("log", base=2)
        plt.ylim(0, 1.05)
        plt.xlabel("Workload (Objects)")
        plt.ylabel("Assigned Execution Weight")
        plt.title(f"Stage 3 Adaptive Engine Weight Split — {filt} ({var.replace('_', ' ')})")
        plt.legend(loc="upper right")
        save_plot(os.path.join(P3_DIR, f"s3_{filt.lower()}_{var.lower()}_weight_split.png"))

        # Energy curve
        plt.figure(figsize=(8.2, 4.5))
        plt.plot(sub["Workload"], sub["Energy_mJ"], marker="o", color="#d62728", linewidth=2, label="Adaptive Tri-Engine Energy")
        plt.xscale("log", base=2)
        plt.yscale("log")
        plt.xlabel("Workload (Objects)")
        plt.ylabel("Energy (mJ, log scale)")
        plt.title(f"Stage 3 Energy Profile — {filt} ({var.replace('_', ' ')})")
        plt.legend()
        save_plot(os.path.join(P3_DIR, f"s3_{filt.lower()}_{var.lower()}_energy_mj.png"))

# ------------------------------------------------------------------------------
# 4. DATASET SEQUENCE ACCURACY & RMSE (KITTI 3D, MOT17, MOT20, nuScenes 3D)
# ------------------------------------------------------------------------------
acc_path = os.path.join(RAW_DIR, "zcu102_live_sequence_accuracy.csv")
dfa = pd.read_csv(acc_path)

acc_summary = dfa.groupby(["Dataset", "Filter"], as_index=False).agg(
    Sequences=("Sequence", "count"),
    Total_Frames=("Frames", "sum"),
    Mean_Orig_Acc=("Orig_Acc_%", "mean"),
    Mean_Upg_Acc=("Upg_Acc_%", "mean"),
    Mean_Acc_Gain=("Acc_Gain_%", "mean"),
    Mean_Orig_RMSE=("Orig_RMSE", "mean"),
    Mean_Upg_RMSE=("Upg_RMSE", "mean"),
)
save_csv(acc_summary, "p3_table05_dataset_accuracy_rmse_summary.csv")
print_banner("DATASET ACCURACY & RMSE SUMMARY (ZCU102 LIVE)")
print(acc_summary.to_string(index=False))

# Grouped bar: Orig vs Upg Accuracy by Dataset & Filter
plt.figure(figsize=(9.0, 4.8))
x_labels = [f"{r.Dataset}\n({r.Filter})" for _, r in acc_summary.iterrows()]
x = np.arange(len(x_labels))
w = 0.36
plt.bar(x - w/2, acc_summary["Mean_Orig_Acc"], width=w, label="Original Acc (%)", color="#7f7f7f", edgecolor="black")
plt.bar(x + w/2, acc_summary["Mean_Upg_Acc"], width=w, label="Upgraded Tri-FPGA Acc (%)", color="#2ca02c", edgecolor="black")
plt.xticks(x, x_labels, rotation=20, ha="right")
plt.ylabel("Accuracy (%)")
plt.ylim(80, 100)
plt.title("ZCU102 Dataset Accuracy: Original vs Upgraded")
plt.legend()
save_plot(os.path.join(PA_DIR, "acc_dataset_orig_vs_upg.png"))

# Grouped bar: Orig vs Upg RMSE by Dataset & Filter
plt.figure(figsize=(9.0, 4.8))
plt.bar(x - w/2, acc_summary["Mean_Orig_RMSE"], width=w, label="Original RMSE", color="#ff7f0e", edgecolor="black")
plt.bar(x + w/2, acc_summary["Mean_Upg_RMSE"], width=w, label="Upgraded Tri-FPGA RMSE", color="#1f77b4", edgecolor="black")
plt.xticks(x, x_labels, rotation=20, ha="right")
plt.ylabel("RMSE (lower is better)")
plt.title("ZCU102 Dataset RMSE: Original vs Upgraded")
plt.legend()
save_plot(os.path.join(PA_DIR, "rmse_dataset_orig_vs_upg.png"))

print_banner("PHASE 1-STYLE FPGA SUITE COMPLETE")
print(f"Summary CSVs saved to : {CSV_OUT} ({csv_count} files)")
print(f"Total new plots saved : {plot_count} PNGs across stage1/stage2/stage3/accuracy folders")
