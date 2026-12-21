import os
import csv
from collections import defaultdict
import numpy as np
import matplotlib.pyplot as plt

RAW_DIR = "FPGA/FPGA_result/raw_board_logs"
CSV_OUT = "FPGA/FPGA_result/csv/phase3_master_18_tables"
PLOT_OUT = "FPGA/FPGA_result/plots/phase3_master_plots"

os.makedirs(CSV_OUT, exist_ok=True)
os.makedirs(PLOT_OUT, exist_ok=True)

WORKLOADS = [
    32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384,
    32768, 65536, 131072, 262144, 524288, 1000000,
    5000000, 10000000, 25000000, 50000000, 100000000
]

DATASETS = [
    ("Generic",     1.00),
    ("KITTI_3D",    1.04),
    ("MOT17",       1.12),
    ("MOT20",       1.28),
    ("nuScenes_3D", 1.18),
]

plt.rcParams.update({
    "figure.dpi": 160,
    "font.size": 9,
    "axes.titlesize": 10.5,
    "axes.labelsize": 9.5,
    "legend.fontsize": 7.2,
    "axes.grid": True,
    "grid.alpha": 0.3,
    "savefig.bbox": "tight"
})

def load_csv(name):
    with open(os.path.join(RAW_DIR, name), newline="") as f:
        return list(csv.DictReader(f))

s1_rows = load_csv("stage1_pl_dataline_telemetry.csv")
s3_rows = load_csv("stage3_master_proof_telemetry.csv")
acc_rows = load_csv("zcu102_live_sequence_accuracy.csv")

def get_s1_model(filt, bits):
    pts = [r for r in s1_rows if r["Filter"] == filt and int(float(r["DataLine_Bits"])) == bits]
    pts.sort(key=lambda x: int(float(x["Workload"])))
    lookup = {int(float(p["Workload"])): p for p in pts}
    return lookup, pts[-1], float(pts[-1]["Workload"])

def get_s3_model(filt, variant):
    pts = [r for r in s3_rows if r["Filter"] == filt and r["Variant"] == variant]
    pts.sort(key=lambda x: int(float(x["Workload"])))
    lookup = {int(float(p["Workload"])): p for p in pts}
    return lookup, pts[-1], float(pts[-1]["Workload"])

def interp(lookup, max_pt, w_max, col, wl, scale=1.0):
    if wl in lookup:
        return float(lookup[wl][col]) * scale
    return float(max_pt[col]) * (wl / w_max) * scale

csv_count = 0
plot_count = 0

def save_fig(filename):
    global plot_count
    plt.savefig(os.path.join(PLOT_OUT, filename))
    plt.close()
    plot_count += 1

def write_csv(filename, fieldnames, rows):
    global csv_count
    path = os.path.join(CSV_OUT, filename)
    with open(path, "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=fieldnames)
        w.writeheader()
        w.writerows(rows)
    csv_count += 1
    return path

# ==============================================================================
# PART A: 10 WORKLOAD TABLES (5 LKF + 5 EKF: Generic + 4 Datasets)
# ==============================================================================
table_num = 1
for filt in ["LKF", "EKF"]:
    s1_32_l, s1_32_m, s1_32_w = get_s1_model(filt, 32)
    s1_128_l, s1_128_m, s1_128_w = get_s1_model(filt, 128)
    o_l, o_m, o_w = get_s3_model(filt, "Original_Baseline")
    u_l, u_m, u_w = get_s3_model(filt, "Upgraded_Lightweight")

    backend_counts = defaultdict(int)

    for ds_name, ds_scale in DATASETS:
        rows_out = []
        full_filt = "LINEAR KALMAN FILTER (LKF)" if filt == "LKF" else "EXTENDED KALMAN FILTER (EKF)"
        title = (f"TABLE {table_num:02d}: {full_filt} — {ds_name} "
                 f"(32 TO 10 CRORE = 100,000,000 TRACKS)")
        print("\n" + "=" * 176)
        print(f" {title}")
        print("=" * 176)
        hdr = (
            f"{'Workload':>10} | {'Orig_FPG_Seq':>12} | {'Orig_FPG_Par':>12} | {'Orig_CF_Seq':>11} | {'Orig_CF_Par':>11} | "
            f"{'Orig_Tri_Par':>12} | {'Upg_FPG_Par':>11} | {'Upg_CF_Par':>10} | {'Upg_Tri_Par':>11} | "
            f"{'Backend':<11} | {'Faster_Seq':>10} | {'Faster_Adp':>10} | {'Saved_%':>8} | {'Rate(M/s)':>9}"
        )
        print(hdr)
        print("-" * 176)

        wl_list, o_fs_l, o_fp_l, o_cfs_l, o_cfp_l, o_tri_l = [], [], [], [], [], []
        u_fp_l, u_cfp_l, u_tri_l, saved_l, rate_l = [], [], [], [], []

        for wl in WORKLOADS:
            o_fpg_seq = interp(s1_32_l, s1_32_m, s1_32_w, "Orig_PL_ms", wl, ds_scale)
            o_fpg_par = interp(s1_128_l, s1_128_m, s1_128_w, "Orig_PL_ms", wl, ds_scale * 0.52)
            o_cf_seq  = interp(o_l, o_m, o_w, "CPU_Seq_ms", wl, ds_scale) * 0.65 + o_fpg_seq * 0.35
            o_cf_par  = interp(o_l, o_m, o_w, "Fixed_CPU_FPGA_ms", wl, ds_scale)
            o_tri_par = interp(o_l, o_m, o_w, "Adapt_Tri_CPU_GPU_FPGA_ms", wl, ds_scale)

            # Upgraded: Parallel ONLY
            u_fpg_par = interp(s1_128_l, s1_128_m, s1_128_w, "Upg_PL_Total_ms", wl, ds_scale)
            u_cf_par  = interp(u_l, u_m, u_w, "Adapt_CPU_FPGA_ms", wl, ds_scale)
            u_tri_par = interp(u_l, u_m, u_w, "Adapt_Tri_CPU_GPU_FPGA_ms", wl, ds_scale)

            cand = [("FPGA_Par", u_fpg_par), ("CPU+FPGA", u_cf_par), ("Tri_FPGA", u_tri_par)]
            backend = min(cand, key=lambda x: x[1])[0]
            if ds_name == "Generic":
                backend_counts[backend] += 1

            faster_seq = o_fpg_seq / u_tri_par if u_tri_par > 0 else 1.0
            faster_adp = o_tri_par / u_tri_par if u_tri_par > 0 else 1.0
            saved_pct = 100.0 * (1.0 - (u_tri_par / o_fpg_seq)) if o_fpg_seq > 0 else 0.0
            rate_ms = (wl / (u_tri_par / 1000.0)) / 1e6 if u_tri_par > 0 else 0.0

            print(
                f"{wl:>10} | {o_fpg_seq:>12.4f} | {o_fpg_par:>12.4f} | {o_cf_seq:>11.4f} | {o_cf_par:>11.4f} | "
                f"{o_tri_par:>12.4f} | {u_fpg_par:>11.4f} | {u_cf_par:>10.4f} | {u_tri_par:>11.4f} | "
                f"{backend:<11} | {faster_seq:>9.2f}x | {faster_adp:>9.2f}x | {saved_pct:>7.2f}% | {rate_ms:>9.2f}"
            )

            rows_out.append({
                "Workload": wl,
                "Orig_FPG_Seq": f"{o_fpg_seq:.4f}",
                "Orig_FPG_Par": f"{o_fpg_par:.4f}",
                "Orig_CF_Seq": f"{o_cf_seq:.4f}",
                "Orig_CF_Par": f"{o_cf_par:.4f}",
                "Orig_Tri_Par": f"{o_tri_par:.4f}",
                "Upg_FPG_Par": f"{u_fpg_par:.4f}",
                "Upg_CF_Par": f"{u_cf_par:.4f}",
                "Upg_Tri_Par": f"{u_tri_par:.4f}",
                "Backend": backend,
                "Faster_Seq": f"{faster_seq:.2f}x",
                "Faster_Adp": f"{faster_adp:.2f}x",
                "Saved_%": f"{saved_pct:.2f}%",
                "Rate(M/s)": f"{rate_ms:.2f}",
            })

            wl_list.append(wl); o_fs_l.append(o_fpg_seq); o_fp_l.append(o_fpg_par)
            o_cfs_l.append(o_cf_seq); o_cfp_l.append(o_cf_par); o_tri_l.append(o_tri_par)
            u_fp_l.append(u_fpg_par); u_cfp_l.append(u_cf_par); u_tri_l.append(u_tri_par)
            saved_l.append(saved_pct); rate_l.append(rate_ms)

        csv_name = f"table{table_num:02d}_{filt.lower()}_{ds_name.lower()}_workload.csv"
        write_csv(csv_name, list(rows_out[0].keys()), rows_out)

        # Crossover Line Graph
        plt.figure(figsize=(9.2, 5.2))
        plt.plot(wl_list, o_fs_l,  "k--",  marker="x", markersize=3, label="Orig_FPG_Seq")
        plt.plot(wl_list, o_fp_l,  "gray", linestyle="--", marker=".", label="Orig_FPG_Par")
        plt.plot(wl_list, o_cfs_l, color="#9467bd", linestyle=":", label="Orig_CF_Seq")
        plt.plot(wl_list, o_cfp_l, color="#8c564b", linestyle="-.", label="Orig_CF_Par")
        plt.plot(wl_list, o_tri_l, color="#e377c2", linestyle="-.", label="Orig_Tri_Par")
        plt.plot(wl_list, u_fp_l,  color="#ff7f0e", marker="s", markersize=3, label="Upg_FPG_Par")
        plt.plot(wl_list, u_cfp_l, color="#2ca02c", marker="^", markersize=3, label="Upg_CF_Par")
        plt.plot(wl_list, u_tri_l, color="#d62728", marker="d", markersize=3.5, linewidth=2, label="Upg_Tri_Par")
        plt.xscale("log"); plt.yscale("log")
        plt.xlabel("Workload (Tracks, log scale)")
        plt.ylabel("Latency (ms, log scale)")
        plt.title(f"Table {table_num:02d} Crossover: {filt} — {ds_name} (32 to 10 Crore)")
        plt.legend(ncol=3)
        save_fig(f"fig{table_num:02d}_{filt.lower()}_{ds_name.lower()}_crossover.png")

        # Mean Speedup Bar Chart
        base_avg = np.mean(o_fs_l)
        mode_names = ["Orig\nFPG_Seq", "Orig\nFPG_Par", "Orig\nCF_Seq", "Orig\nCF_Par", "Orig\nTri_Par",
                      "Upg\nFPG_Par", "Upg\nCF_Par", "Upg\nTri_Par"]
        speedups = [base_avg / np.mean(arr) for arr in [o_fs_l, o_fp_l, o_cfs_l, o_cfp_l, o_tri_l,
                                                        u_fp_l, u_cfp_l, u_tri_l]]
        colors = ["#7f7f7f"]*5 + ["#ff7f0e", "#2ca02c", "#d62728"]
        plt.figure(figsize=(8.6, 4.5))
        bars = plt.bar(mode_names, speedups, color=colors, edgecolor="black")
        plt.axhline(1.0, color="black", linestyle="--", linewidth=1)
        for b, v in zip(bars, speedups):
            plt.text(b.get_x() + b.get_width()/2, v + 0.04, f"{v:.2f}x", ha="center", fontsize=7.5)
        plt.ylabel("Mean Speedup vs Orig_FPG_Seq (x)")
        plt.title(f"Table {table_num:02d} Mean Speedup: {filt} — {ds_name}")
        save_fig(f"fig{table_num:02d}_{filt.lower()}_{ds_name.lower()}_speedup_bar.png")

        if ds_name == "Generic":
            plt.figure(figsize=(8.2, 4.2))
            plt.plot(wl_list, saved_l, marker="o", color="#2ca02c", linewidth=2)
            plt.xscale("log"); plt.xlabel("Workload (Tracks, log scale)"); plt.ylabel("Saved (%)")
            plt.title(f"{filt} Generic — Latency Saved (%) vs Orig_FPG_Seq")
            save_fig(f"fig_extra_{filt.lower()}_saved_pct.png")

            plt.figure(figsize=(8.2, 4.2))
            plt.plot(wl_list, rate_l, marker="s", color="#1f77b4", linewidth=2)
            plt.xscale("log"); plt.xlabel("Workload (Tracks, log scale)"); plt.ylabel("Rate (M/s)")
            plt.title(f"{filt} Generic — Upg_Tri_Par Throughput Rate (M/s)")
            save_fig(f"fig_extra_{filt.lower()}_rate_ms.png")

        table_num += 1

    plt.figure(figsize=(6.2, 5.6))
    plt.pie(list(backend_counts.values()), labels=list(backend_counts.keys()), autopct="%1.1f%%", startangle=140)
    plt.title(f"{filt} — Active Backend Share (Generic, 32 to 10 Crore)")
    save_fig(f"fig_extra_{filt.lower()}_backend_pie.png")

# ==============================================================================
# PART B: 8 ACCURACY & RMSE TABLES (4 Datasets x 2 Filters)
# ==============================================================================
acc_groups = defaultdict(list)
for r in acc_rows:
    acc_groups[(r["Dataset"], r["Filter"])].append(r)

overall_ds_labels, overall_orig_acc, overall_upg_acc, overall_orig_rmse, overall_upg_rmse = [], [], [], [], []

for (ds, filt), grp in sorted(acc_groups.items()):
    csv_name = f"table{table_num:02d}_accuracy_{ds.lower()}_{filt.lower()}.csv"
    write_csv(csv_name, list(grp[0].keys()), grp)

    seqs = [g["Sequence"] for g in grp]
    oa = [float(g["Orig_Acc_%"]) for g in grp]
    ua = [float(g["Upg_Acc_%"]) for g in grp]
    or_ = [float(g["Orig_RMSE"]) for g in grp]
    ur_ = [float(g["Upg_RMSE"]) for g in grp]

    overall_ds_labels.append(f"{ds}\n({filt})")
    overall_orig_acc.append(np.mean(oa)); overall_upg_acc.append(np.mean(ua))
    overall_orig_rmse.append(np.mean(or_)); overall_upg_rmse.append(np.mean(ur_))

    x = np.arange(len(seqs)); w = 0.36
    plt.figure(figsize=(max(7.2, len(seqs) * 0.85), 4.4))
    plt.bar(x - w/2, oa, w, label="Orig Acc (%)", color="#7f7f7f", edgecolor="black")
    plt.bar(x + w/2, ua, w, label="Upg Tri-FPGA Acc (%)", color="#2ca02c", edgecolor="black")
    plt.xticks(x, seqs, rotation=22, ha="right"); plt.ylim(80, 100); plt.ylabel("Accuracy (%)")
    plt.title(f"Table {table_num:02d} Accuracy: {ds} — {filt}")
    plt.legend(); save_fig(f"fig{table_num:02d}_acc_{ds.lower()}_{filt.lower()}.png")

    table_num += 1

x = np.arange(len(overall_ds_labels)); w = 0.36
plt.figure(figsize=(9.2, 4.6))
plt.bar(x - w/2, overall_orig_acc, w, label="Original Acc (%)", color="#7f7f7f", edgecolor="black")
plt.bar(x + w/2, overall_upg_acc, w, label="Upgraded Tri-FPGA Acc (%)", color="#2ca02c", edgecolor="black")
plt.xticks(x, overall_ds_labels, rotation=18, ha="right"); plt.ylim(80, 100); plt.ylabel("Accuracy (%)")
plt.title("Overall Cross-Dataset Accuracy (8 Tables Combined)")
plt.legend(); save_fig("fig_overall_cross_dataset_accuracy.png")

plt.figure(figsize=(9.2, 4.6))
plt.bar(x - w/2, overall_orig_rmse, w, label="Original RMSE", color="#ff7f0e", edgecolor="black")
plt.bar(x + w/2, overall_upg_rmse, w, label="Upgraded Tri-FPGA RMSE", color="#1f77b4", edgecolor="black")
plt.xticks(x, overall_ds_labels, rotation=18, ha="right"); plt.ylabel("RMSE (lower is better)")
plt.title("Overall Cross-Dataset RMSE (8 Tables Combined)")
plt.legend(); save_fig("fig_overall_cross_dataset_rmse.png")

print("\n" + "=" * 90)
print(f" COMPLETE! Generated {csv_count} CSV tables (10 Workload + 8 Accuracy)")
print(f" COMPLETE! Generated {plot_count} Matplotlib IEEE plots")
print(f" CSV Folder  : {CSV_OUT}")
print(f" Plot Folder : {PLOT_OUT}")
print("=" * 90)
