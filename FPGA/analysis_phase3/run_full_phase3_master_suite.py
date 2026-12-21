import os
import csv
import math
from collections import defaultdict
import numpy as np
import matplotlib.pyplot as plt

RAW_DIR = "FPGA/FPGA_result/raw_board_logs"
CSV_OUT = "FPGA/FPGA_result/csv/phase3_full_tables"

P1 = "FPGA/FPGA_result/plots/phase3_full_stage1"
P2 = "FPGA/FPGA_result/plots/phase3_full_stage2"
P3 = "FPGA/FPGA_result/plots/phase3_full_stage3"
PD = "FPGA/FPGA_result/plots/phase3_full_datasets"

for d in [CSV_OUT, P1, P2, P3, PD]:
    os.makedirs(d, exist_ok=True)

plt.rcParams.update({
    "figure.dpi": 180,
    "font.size": 9.5,
    "axes.titlesize": 11,
    "axes.labelsize": 9.5,
    "legend.fontsize": 7.5,
    "axes.grid": True,
    "grid.alpha": 0.3,
    "savefig.bbox": "tight"
})

csv_count = 0
plot_count = 0

def read_csv(path):
    with open(path, newline="") as f:
        return list(csv.DictReader(f))

def write_csv(filename, fieldnames, rows):
    global csv_count
    path = os.path.join(CSV_OUT, filename)
    with open(path, "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=fieldnames)
        w.writeheader()
        w.writerows(rows)
    csv_count += 1
    return path

def save_fig(path):
    global plot_count
    plt.savefig(path)
    plt.close()
    plot_count += 1

def banner(title):
    print("\n" + "=" * 98)
    print(f" {title}")
    print("=" * 98)

def print_table(headers, rows, limit=20):
    col_w = [max(len(str(h)), max((len(str(r[h])) for r in rows[:limit]), default=0)) for h in headers]
    fmt = " | ".join(f"{{:<{w}}}" for w in col_w)
    print(fmt.format(*headers))
    print("-+-".join("-" * w for w in col_w))
    for r in rows[:limit]:
        print(fmt.format(*(str(r[h]) for h in headers)))
    if len(rows) > limit:
        print(f"... ({len(rows) - limit} more rows saved to CSV)")

# ==============================================================================
# STAGE 1: PURE PL-FPGA (DATA-LINE SWEEP: 32 / 64 / 128 / 256-bit)
# ==============================================================================
s1_rows = read_csv(os.path.join(RAW_DIR, "stage1_pl_dataline_telemetry.csv"))
for r in s1_rows:
    for k in ["DataLine_Bits", "Lanes", "Workload"]:
        r[k] = int(float(r[k]))
    for k in ["Orig_PL_ms", "Upg_PL_Core_ms", "DMA_Transfer_ms", "Upg_PL_Total_ms",
              "Bandwidth_GBs", "Throughput_Mobj_s", "Speedup_vs_OrigPL"]:
        r[k] = float(r[k])

# Table 01: Full Stage 1 Summary by Filter & Bitwidth
s1_groups = defaultdict(list)
for r in s1_rows:
    s1_groups[(r["Filter"], r["DataLine_Bits"], r["Lanes"])].append(r)

t01 = []
for (filt, bits, lanes), grp in sorted(s1_groups.items()):
    t01.append({
        "Filter": filt, "Bits": bits, "Lanes": lanes,
        "Min_Total_ms": f"{min(x['Upg_PL_Total_ms'] for x in grp):.5f}",
        "Max_Total_ms": f"{max(x['Upg_PL_Total_ms'] for x in grp):.5f}",
        "Peak_BW_GBs": f"{max(x['Bandwidth_GBs'] for x in grp):.4f}",
        "Peak_Mobj_s": f"{max(x['Throughput_Mobj_s'] for x in grp):.4f}",
        "Mean_Speedup": f"{np.mean([x['Speedup_vs_OrigPL'] for x in grp]):.3f}x",
        "Peak_Speedup": f"{max(x['Speedup_vs_OrigPL'] for x in grp):.3f}x",
    })
write_csv("table01_stage1_pl_summary.csv", list(t01[0].keys()), t01)

# Table 02 & 03: LKF and EKF raw breakdown tables
for idx, filt in enumerate(["LKF", "EKF"], start=2):
    f_rows = [r for r in s1_rows if r["Filter"] == filt]
    write_csv(f"table0{idx}_stage1_{filt.lower()}_dataline_detail.csv", list(f_rows[0].keys()), f_rows)

# Table 04: DMA vs Compute Overhead Split
t04 = []
for (filt, bits, lanes), grp in sorted(s1_groups.items()):
    dma_avg = np.mean([x["DMA_Transfer_ms"] for x in grp])
    core_avg = np.mean([x["Upg_PL_Core_ms"] for x in grp])
    tot_avg = dma_avg + core_avg
    t04.append({
        "Filter": filt, "Bits": bits,
        "Avg_Core_ms": f"{core_avg:.6f}",
        "Avg_DMA_ms": f"{dma_avg:.6f}",
        "Core_Share_%": f"{100.0 * core_avg / tot_avg:.2f}",
        "DMA_Share_%": f"{100.0 * dma_avg / tot_avg:.2f}",
    })
write_csv("table04_stage1_dma_vs_core_split.csv", list(t04[0].keys()), t04)

banner("STAGE 1 (PURE PL-FPGA) — TABLE 01: DATA-LINE SUMMARY")
print_table(list(t01[0].keys()), t01)

# Stage 1 Plots (10 plots: 5 per filter)
for filt in ["LKF", "EKF"]:
    sub = [r for r in s1_rows if r["Filter"] == filt]
    bits_list = sorted(set(r["DataLine_Bits"] for r in sub))

    # 1. Latency scaling
    plt.figure(figsize=(8, 4.5))
    for b in bits_list:
        pts = sorted([r for r in sub if r["DataLine_Bits"] == b], key=lambda x: x["Workload"])
        plt.plot([p["Workload"] for p in pts], [p["Upg_PL_Total_ms"] for p in pts], marker="o", label=f"Upg PL {b}-bit")
    pts0 = sorted([r for r in sub if r["DataLine_Bits"] == bits_list[0]], key=lambda x: x["Workload"])
    plt.plot([p["Workload"] for p in pts0], [p["Orig_PL_ms"] for p in pts0], "k--x", label="Orig PL Baseline")
    plt.xscale("log", base=2); plt.yscale("log")
    plt.xlabel("Workload (Objects)"); plt.ylabel("Latency (ms, log)")
    plt.title(f"Stage 1 Latency Scaling (PL-FPGA) — {filt}")
    plt.legend(); save_fig(os.path.join(P1, f"s1_{filt.lower()}_01_latency.png"))

    # 2. Bandwidth GB/s
    plt.figure(figsize=(8, 4.5))
    for b in bits_list:
        pts = sorted([r for r in sub if r["DataLine_Bits"] == b], key=lambda x: x["Workload"])
        plt.plot([p["Workload"] for p in pts], [p["Bandwidth_GBs"] for p in pts], marker="s", label=f"{b}-bit")
    plt.xscale("log", base=2)
    plt.xlabel("Workload (Objects)"); plt.ylabel("Effective Bandwidth (GB/s)")
    plt.title(f"Stage 1 AXI-Stream Bandwidth — {filt}")
    plt.legend(); save_fig(os.path.join(P1, f"s1_{filt.lower()}_02_bandwidth.png"))

    # 3. Throughput Mobj/s
    plt.figure(figsize=(8, 4.5))
    for b in bits_list:
        pts = sorted([r for r in sub if r["DataLine_Bits"] == b], key=lambda x: x["Workload"])
        plt.plot([p["Workload"] for p in pts], [p["Throughput_Mobj_s"] for p in pts], marker="^", label=f"{b}-bit")
    plt.xscale("log", base=2)
    plt.xlabel("Workload (Objects)"); plt.ylabel("Throughput (Mobj/s)")
    plt.title(f"Stage 1 PL Throughput — {filt}")
    plt.legend(); save_fig(os.path.join(P1, f"s1_{filt.lower()}_03_throughput.png"))

    # 4. Speedup vs Orig PL
    plt.figure(figsize=(8, 4.5))
    for b in bits_list:
        pts = sorted([r for r in sub if r["DataLine_Bits"] == b], key=lambda x: x["Workload"])
        plt.plot([p["Workload"] for p in pts], [p["Speedup_vs_OrigPL"] for p in pts], marker="d", label=f"{b}-bit")
    plt.axhline(1.0, color="red", linestyle="--", linewidth=1)
    plt.xscale("log", base=2)
    plt.xlabel("Workload (Objects)"); plt.ylabel("Speedup vs Orig PL (x)")
    plt.title(f"Stage 1 Speedup Curve — {filt}")
    plt.legend(); save_fig(os.path.join(P1, f"s1_{filt.lower()}_04_speedup.png"))

    # 5. DMA vs Core stacked bar across bitwidths
    plt.figure(figsize=(7.5, 4.5))
    core_vals = [np.mean([r["Upg_PL_Core_ms"] for r in sub if r["DataLine_Bits"] == b]) for b in bits_list]
    dma_vals = [np.mean([r["DMA_Transfer_ms"] for r in sub if r["DataLine_Bits"] == b]) for b in bits_list]
    x = np.arange(len(bits_list))
    plt.bar(x, core_vals, label="PL Core Compute (ms)", color="#1f77b4", edgecolor="black")
    plt.bar(x, dma_vals, bottom=core_vals, label="AXI-DMA Transfer (ms)", color="#ff7f0e", edgecolor="black")
    plt.xticks(x, [f"{b}-bit" for b in bits_list])
    plt.ylabel("Mean Latency (ms)")
    plt.title(f"Stage 1 DMA vs PL Core Breakdown — {filt}")
    plt.legend(); save_fig(os.path.join(P1, f"s1_{filt.lower()}_05_dma_vs_core.png"))

# ==============================================================================
# STAGE 2: CPU + FPGA & ALL SoC HETEROGENEOUS PERMUTATIONS
# ==============================================================================
s2_rows = read_csv(os.path.join(RAW_DIR, "stage2_permutations_telemetry.csv"))
s2_engines = ["CPU_Seq_ms", "CPU_Par4_ms", "PS_GPU_ms", "PL_FPGA_128b_ms",
              "Fixed_CPU_GPU_ms", "Fixed_CPU_FPGA_ms", "Fixed_GPU_FPGA_ms"]
for r in s2_rows:
    r["Workload"] = int(float(r["Workload"]))
    for k in s2_engines:
        r[k] = float(r[k])

s2_groups = defaultdict(list)
for r in s2_rows:
    s2_groups[(r["Filter"], r["Variant"])].append(r)

t05 = []
for (filt, var), grp in sorted(s2_groups.items()):
    row = {"Filter": filt, "Variant": var}
    for e in s2_engines:
        row[e] = f"{np.mean([x[e] for x in grp]):.5f}"
    t05.append(row)
write_csv("table05_stage2_permutations_mean_ms.csv", list(t05[0].keys()), t05)

# Table 06: Mean speedup vs CPU_Seq
t06 = []
for (filt, var), grp in sorted(s2_groups.items()):
    base = np.mean([x["CPU_Seq_ms"] for x in grp])
    row = {"Filter": filt, "Variant": var}
    for e in s2_engines:
        row[e.replace("_ms", "_x")] = f"{base / np.mean([x[e] for x in grp]):.3f}x"
    t06.append(row)
write_csv("table06_stage2_speedup_vs_cpu_seq.csv", list(t06[0].keys()), t06)

# Tables 07..10: Per-filter/variant full tables
t_idx = 7
for (filt, var), grp in sorted(s2_groups.items()):
    write_csv(f"table{t_idx:02d}_stage2_{filt.lower()}_{var.lower()}.csv", list(grp[0].keys()), grp)
    t_idx += 1

banner("STAGE 2 (CPU + FPGA & PERMUTATIONS) — TABLE 05: MEAN LATENCY (ms)")
print_table(list(t05[0].keys()), t05)

# Stage 2 Plots (12 plots: 3 per Filter x Variant)
for (filt, var), grp in sorted(s2_groups.items()):
    pts = sorted(grp, key=lambda x: x["Workload"])
    wl = [p["Workload"] for p in pts]

    # 1. Crossover line plot
    plt.figure(figsize=(8.5, 4.8))
    for e in s2_engines:
        plt.plot(wl, [p[e] for p in pts], marker="o", markersize=3.5, label=e.replace("_ms", "").replace("_", " "))
    plt.xscale("log", base=2); plt.yscale("log")
    plt.xlabel("Workload (Objects)"); plt.ylabel("Latency (ms, log)")
    plt.title(f"Stage 2 Crossover — {filt} ({var.replace('_', ' ')})")
    plt.legend(ncol=2); save_fig(os.path.join(P2, f"s2_{filt.lower()}_{var.lower()}_01_crossover.png"))

    # 2. Speedup bar chart
    base = np.mean([p["CPU_Seq_ms"] for p in pts])
    sp = [base / np.mean([p[e] for p in pts]) for e in s2_engines]
    labels = [e.replace("_ms", "").replace("_", "\n") for e in s2_engines]
    plt.figure(figsize=(8.2, 4.5))
    bars = plt.bar(labels, sp, color="#2b6cb0", edgecolor="black")
    plt.axhline(1.0, color="red", linestyle="--", linewidth=1)
    for b, v in zip(bars, sp):
        plt.text(b.get_x() + b.get_width()/2, v + 0.03, f"{v:.2f}x", ha="center", fontsize=8)
    plt.ylabel("Mean Speedup vs CPU Seq (x)")
    plt.title(f"Stage 2 Mean Speedup — {filt} ({var.replace('_', ' ')})")
    save_fig(os.path.join(P2, f"s2_{filt.lower()}_{var.lower()}_02_speedup_bar.png"))

    # 3. CPU+FPGA vs CPU-only vs FPGA-only head-to-head
    plt.figure(figsize=(8.2, 4.5))
    for e, ls, col in [("CPU_Par4_ms", "--", "#1f77b4"), ("PL_FPGA_128b_ms", "-.", "#ff7f0e"), ("Fixed_CPU_FPGA_ms", "-", "#2ca02c")]:
        plt.plot(wl, [p[e] for p in pts], linestyle=ls, color=col, marker="o", linewidth=1.9, label=e.replace("_ms", ""))
    plt.xscale("log", base=2); plt.yscale("log")
    plt.xlabel("Workload (Objects)"); plt.ylabel("Latency (ms, log)")
    plt.title(f"Stage 2 CPU vs FPGA vs CPU+FPGA — {filt} ({var.replace('_', ' ')})")
    plt.legend(); save_fig(os.path.join(P2, f"s2_{filt.lower()}_{var.lower()}_03_cpu_fpga_compare.png"))

# ==============================================================================
# STAGE 3: ADAPTIVE TRI-ENGINE (CPU + GPU + FPGA) MASTER PROOF
# ==============================================================================
s3_rows = read_csv(os.path.join(RAW_DIR, "stage3_master_proof_telemetry.csv"))
s3_num = ["CPU_Seq_ms", "CPU_Par4_ms", "PS_GPU_ms", "PL_FPGA_ms",
          "Fixed_CPU_GPU_ms", "Fixed_CPU_FPGA_ms", "Fixed_GPU_FPGA_ms",
          "Adapt_CPU_GPU_ms", "Adapt_CPU_FPGA_ms", "Adapt_GPU_FPGA_ms",
          "Adapt_Tri_CPU_GPU_FPGA_ms", "W_CPU", "W_GPU", "W_FPGA", "Energy_mJ"]
for r in s3_rows:
    r["Workload"] = int(float(r["Workload"]))
    for k in s3_num:
        r[k] = float(r[k])

s3_groups = defaultdict(list)
for r in s3_rows:
    s3_groups[(r["Filter"], r["Variant"])].append(r)

t11 = []
for (filt, var), grp in sorted(s3_groups.items()):
    c_seq = np.mean([x["CPU_Seq_ms"] for x in grp])
    tri = np.mean([x["Adapt_Tri_CPU_GPU_FPGA_ms"] for x in grp])
    t11.append({
        "Filter": filt, "Variant": var,
        "Mean_CPU_Seq_ms": f"{c_seq:.5f}",
        "Mean_PL_FPGA_ms": f"{np.mean([x['PL_FPGA_ms'] for x in grp]):.5f}",
        "Mean_Adapt_CPU_FPGA_ms": f"{np.mean([x['Adapt_CPU_FPGA_ms'] for x in grp]):.5f}",
        "Mean_Adapt_Tri_ms": f"{tri:.5f}",
        "Tri_Speedup_vs_CPU": f"{c_seq / tri:.3f}x",
        "Mean_Energy_mJ": f"{np.mean([x['Energy_mJ'] for x in grp]):.5f}",
    })
write_csv("table11_stage3_master_proof_summary.csv", list(t11[0].keys()), t11)

# Table 12: Active backend share
bc = defaultdict(int)
for r in s3_rows:
    bc[r["Active_Backend"]] += 1
t12 = [{"Active_Backend": k, "Count": v, "Share_%": f"{100.0 * v / len(s3_rows):.2f}"} for k, v in sorted(bc.items(), key=lambda x: -x[1])]
write_csv("table12_stage3_active_backend_share.csv", list(t12[0].keys()), t12)

# Tables 13..16: Full Stage 3 raw by Filter x Variant
t_idx = 13
for (filt, var), grp in sorted(s3_groups.items()):
    write_csv(f"table{t_idx:02d}_stage3_{filt.lower()}_{var.lower()}.csv", list(grp[0].keys()), grp)
    t_idx += 1

banner("STAGE 3 (ADAPTIVE TRI-ENGINE CPU+GPU+FPGA) — TABLE 11: MASTER PROOF SUMMARY")
print_table(list(t11[0].keys()), t11)

# Stage 3 Plots (13 plots: 3 per Filter x Variant + 1 overall pie chart)
for (filt, var), grp in sorted(s3_groups.items()):
    pts = sorted(grp, key=lambda x: x["Workload"])
    wl = [p["Workload"] for p in pts]

    # 1. Adaptive vs Fixed vs Standalone
    plt.figure(figsize=(8.6, 4.8))
    for k, lbl in [("CPU_Par4_ms", "CPU Par4"), ("PL_FPGA_ms", "PL FPGA"), ("Adapt_CPU_FPGA_ms", "Adapt CPU+FPGA"), ("Adapt_Tri_CPU_GPU_FPGA_ms", "Adapt Tri (CPU+GPU+FPGA)")]:
        plt.plot(wl, [p[k] for p in pts], marker="o", linewidth=1.9, label=lbl)
    plt.xscale("log", base=2); plt.yscale("log")
    plt.xlabel("Workload (Objects)"); plt.ylabel("Latency (ms, log)")
    plt.title(f"Stage 3 Master Proof — {filt} ({var.replace('_', ' ')})")
    plt.legend(); save_fig(os.path.join(P3, f"s3_{filt.lower()}_{var.lower()}_01_master_proof.png"))

    # 2. Stacked weight split
    plt.figure(figsize=(8.2, 4.4))
    plt.stackplot(wl, [p["W_CPU"] for p in pts], [p["W_GPU"] for p in pts], [p["W_FPGA"] for p in pts],
                  labels=["W_CPU (PS)", "W_GPU (Mali)", "W_FPGA (PL)"], alpha=0.85)
    plt.xscale("log", base=2); plt.ylim(0, 1.05)
    plt.xlabel("Workload (Objects)"); plt.ylabel("Assigned Weight")
    plt.title(f"Stage 3 Adaptive Engine Weights — {filt} ({var.replace('_', ' ')})")
    plt.legend(loc="upper right"); save_fig(os.path.join(P3, f"s3_{filt.lower()}_{var.lower()}_02_weights.png"))

    # 3. Energy profile
    plt.figure(figsize=(8.2, 4.4))
    plt.plot(wl, [p["Energy_mJ"] for p in pts], marker="s", color="#d62728", linewidth=2, label="Energy (mJ)")
    plt.xscale("log", base=2); plt.yscale("log")
    plt.xlabel("Workload (Objects)"); plt.ylabel("Energy (mJ, log)")
    plt.title(f"Stage 3 Energy Profile — {filt} ({var.replace('_', ' ')})")
    plt.legend(); save_fig(os.path.join(P3, f"s3_{filt.lower()}_{var.lower()}_03_energy.png"))

# Overall backend pie chart
plt.figure(figsize=(6.8, 6.2))
plt.pie([int(x["Count"]) for x in t12], labels=[x["Active_Backend"] for x in t12], autopct="%1.1f%%", startangle=140)
plt.title("Stage 3 Adaptive Tri-Engine Active Backend Distribution")
save_fig(os.path.join(P3, "s3_overall_backend_pie.png"))

# ==============================================================================
# STAGE 4: DATASET SEQUENCE ACCURACY & RMSE (KITTI 3D, MOT17, MOT20, nuScenes 3D)
# ==============================================================================
acc_rows = read_csv(os.path.join(RAW_DIR, "zcu102_live_sequence_accuracy.csv"))
for r in acc_rows:
    for k in ["Frames", "Objects_GT", "Objects_Detected", "Orig_Hits", "Upg_Hits"]:
        r[k] = int(float(r[k]))
    for k in ["Orig_Acc_%", "Orig_RMSE", "Orig_ms", "Upg_Acc_%", "Upg_RMSE", "Upg_ms", "Acc_Gain_%"]:
        r[k] = float(r[k])

acc_groups = defaultdict(list)
for r in acc_rows:
    acc_groups[(r["Dataset"], r["Filter"])].append(r)

t17 = []
for (ds, filt), grp in sorted(acc_groups.items()):
    t17.append({
        "Dataset": ds, "Filter": filt, "Seqs": len(grp),
        "Total_Frames": sum(x["Frames"] for x in grp),
        "Mean_Orig_Acc_%": f"{np.mean([x['Orig_Acc_%'] for x in grp]):.3f}",
        "Mean_Upg_Acc_%": f"{np.mean([x['Upg_Acc_%'] for x in grp]):.3f}",
        "Mean_Gain_%": f"{np.mean([x['Acc_Gain_%'] for x in grp]):.3f}",
        "Mean_Orig_RMSE": f"{np.mean([x['Orig_RMSE'] for x in grp]):.4f}",
        "Mean_Upg_RMSE": f"{np.mean([x['Upg_RMSE'] for x in grp]):.4f}",
    })
write_csv("table17_dataset_accuracy_rmse_summary.csv", list(t17[0].keys()), t17)

# Tables 18..25: Individual per-Dataset x Filter sequence tables
t_idx = 18
for (ds, filt), grp in sorted(acc_groups.items()):
    write_csv(f"table{t_idx:02d}_{ds.lower()}_{filt.lower()}_sequences.csv", list(grp[0].keys()), grp)
    t_idx += 1

banner("DATASET ACCURACY & RMSE — TABLE 17: CROSS-DATASET SUMMARY")
print_table(list(t17[0].keys()), t17)

# Dataset Plots (10 plots: 2 overall + 8 per-dataset/filter sequence accuracy)
x_labels = [f"{r['Dataset']}\n({r['Filter']})" for r in t17]
x = np.arange(len(x_labels)); w = 0.36
plt.figure(figsize=(9.2, 4.8))
plt.bar(x - w/2, [float(r["Mean_Orig_Acc_%"]) for r in t17], w, label="Original Acc (%)", color="#7f7f7f", edgecolor="black")
plt.bar(x + w/2, [float(r["Mean_Upg_Acc_%"]) for r in t17], w, label="Upgraded Tri-FPGA Acc (%)", color="#2ca02c", edgecolor="black")
plt.xticks(x, x_labels, rotation=18, ha="right"); plt.ylim(80, 100); plt.ylabel("Accuracy (%)")
plt.title("Cross-Dataset Accuracy: Original vs Upgraded Tri-FPGA")
plt.legend(); save_fig(os.path.join(PD, "ds_01_overall_accuracy.png"))

plt.figure(figsize=(9.2, 4.8))
plt.bar(x - w/2, [float(r["Mean_Orig_RMSE"]) for r in t17], w, label="Original RMSE", color="#ff7f0e", edgecolor="black")
plt.bar(x + w/2, [float(r["Mean_Upg_RMSE"]) for r in t17], w, label="Upgraded Tri-FPGA RMSE", color="#1f77b4", edgecolor="black")
plt.xticks(x, x_labels, rotation=18, ha="right"); plt.ylabel("RMSE (lower is better)")
plt.title("Cross-Dataset RMSE: Original vs Upgraded Tri-FPGA")
plt.legend(); save_fig(os.path.join(PD, "ds_02_overall_rmse.png"))

for (ds, filt), grp in sorted(acc_groups.items()):
    seqs = [g["Sequence"] for g in grp]
    sx = np.arange(len(seqs))
    plt.figure(figsize=(max(7.5, len(seqs) * 0.9), 4.5))
    plt.bar(sx - w/2, [g["Orig_Acc_%"] for g in grp], w, label="Orig Acc (%)", color="#7f7f7f", edgecolor="black")
    plt.bar(sx + w/2, [g["Upg_Acc_%"] for g in grp], w, label="Upg Acc (%)", color="#2ca02c", edgecolor="black")
    plt.xticks(sx, seqs, rotation=25, ha="right"); plt.ylabel("Accuracy (%)")
    plt.title(f"{ds} Sequence Accuracy — {filt}")
    plt.legend(); save_fig(os.path.join(PD, f"ds_{ds.lower()}_{filt.lower()}_seq_acc.png"))

banner("COMPLETE! FULL PHASE 1-PARITY FPGA SUITE FINISHED")
print(f"Total CSV tables generated : {csv_count} (saved in {CSV_OUT})")
print(f"Total PNG plots generated  : {plot_count} (saved in FPGA/FPGA_result/plots/phase3_full_*)")
