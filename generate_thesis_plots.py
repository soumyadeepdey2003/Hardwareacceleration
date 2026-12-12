import os
import glob
import shutil
import pandas as pd
import numpy as np
import matplotlib.pyplot as plt

plt.rcParams.update({
    "font.family": "serif",
    "font.size": 9,
    "axes.titlesize": 10,
    "axes.labelsize": 9,
    "legend.fontsize": 7.2,
    "xtick.labelsize": 8,
    "ytick.labelsize": 8,
    "figure.dpi": 300,
    "savefig.bbox": "tight",
    "savefig.pad_inches": 0.05
})

OUT_DIR = os.path.join("results", "plots")
os.makedirs(OUT_DIR, exist_ok=True)

# 1. Preserve fig_kitti_seq0000_frame_trace.png if present anywhere, then delete ALL old PNGs
KEEP_FILE = "fig_kitti_seq0000_frame_trace.png"
saved_trace_bytes = None
for search_dir in [".", "results", OUT_DIR, os.path.join("results", "thesis_plots")]:
    candidate = os.path.join(search_dir, KEEP_FILE)
    if os.path.exists(candidate):
        with open(candidate, "rb") as fh:
            saved_trace_bytes = fh.read()
        break

# Delete all PNGs in root, results/, results/plots/, and remove stale results/thesis_plots/
for folder in [".", "results", OUT_DIR]:
    if os.path.isdir(folder):
        for f in os.listdir(folder):
            if f.endswith(".png"):
                os.remove(os.path.join(folder, f))

stale_dir = os.path.join("results", "thesis_plots")
if os.path.isdir(stale_dir):
    shutil.rmtree(stale_dir)

# Restore fig_kitti_seq0000_frame_trace.png into results/plots/
if saved_trace_bytes is not None:
    with open(os.path.join(OUT_DIR, KEEP_FILE), "wb") as fh:
        fh.write(saved_trace_bytes)

BENCHMARKS = ["gen", "kitti", "mot17", "mot20", "nuscenes"]
BENCH_LABELS = {
    "gen": "Generalized",
    "kitti": "KITTI 3D",
    "mot17": "MOT17",
    "mot20": "MOT20",
    "nuscenes": "nuScenes 3D"
}

def find_csv(bench, flt):
    all_csvs = glob.glob("**/*.csv", recursive=True)
    aliases = {
        "gen": ["gen", "general", "synthetic"],
        "kitti": ["kitti"],
        "mot17": ["mot17"],
        "mot20": ["mot20"],
        "nuscenes": ["nuscenes", "nuscene"]
    }[bench]
    for path in all_csvs:
        name = os.path.basename(path).lower()
        if "acc" in name or "accuracy" in name or "summary" in name:
            continue
        if flt in name and any(a in name for a in aliases):
            return path
    return None

REP_WORKLOADS = [32, 1024, 16384, 131072, 100000000]
REP_LABELS = ["32", "1K", "16K", "131K", "100M"]

def plot_timing_bars(df, bench, flt):
    sub = df[df["Workload"].isin(REP_WORKLOADS)].copy()
    x = np.arange(len(sub))

    # Set 1: All 6 Execution Stages
    stages = ["Orig_Seq", "Orig_Par", "Orig_GPU", "Upg_Seq", "Upg_Par", "Upg_GPU"]
    colors = ["#8c969e", "#5c768d", "#2b5c8f", "#f4a582", "#d6604d", "#b2182b"]
    width = 0.13

    fig, ax = plt.subplots(figsize=(5.4, 2.7))
    for i, (col, c) in enumerate(zip(stages, colors)):
        ax.bar(x + (i - 2.5) * width, sub[col], width, label=col, color=c, edgecolor="black", linewidth=0.3)

    ax.set_yscale("log")
    ax.set_xticks(x)
    ax.set_xticklabels(REP_LABELS)
    ax.set_xlabel("Workload Batch Size (Tracks)")
    ax.set_ylabel("Execution Time (ms, log)")
    ax.set_title(f"{BENCH_LABELS[bench]} ({flt.upper()}) - Stage Execution Timing")
    ax.grid(axis="y", linestyle="--", alpha=0.4)
    ax.legend(ncol=3, loc="upper left", frameon=True)
    fig.savefig(os.path.join(OUT_DIR, f"fig_time_stages_{bench}_{flt}.png"))
    plt.close(fig)

    # Set 2: Adaptive Dispatcher Comparison (Orig_Adapt vs Upg_Adapt)
    fig, ax = plt.subplots(figsize=(4.8, 2.5))
    w2 = 0.34
    ax.bar(x - w2/2, sub["Orig_Adapt"], w2, label="Orig_Adapt", color="#4a7bb7", edgecolor="black", linewidth=0.4)
    ax.bar(x + w2/2, sub["Upg_Adapt"], w2, label="Upg_Adapt (Proposed)", color="#d95f02", edgecolor="black", linewidth=0.4)

    ax.set_yscale("log")
    ax.set_xticks(x)
    ax.set_xticklabels(REP_LABELS)
    ax.set_xlabel("Workload Batch Size (Tracks)")
    ax.set_ylabel("Adaptive Latency (ms, log)")
    ax.set_title(f"{BENCH_LABELS[bench]} ({flt.upper()}) - Adaptive Dispatcher Timing")
    ax.grid(axis="y", linestyle="--", alpha=0.4)
    ax.legend(loc="upper left")
    fig.savefig(os.path.join(OUT_DIR, f"fig_time_adapt_{bench}_{flt}.png"))
    plt.close(fig)

def plot_saddle_curves(df, bench, flt):
    fig, ax = plt.subplots(figsize=(4.8, 2.6))
    ax.loglog(df["Workload"], df["Orig_Seq"], "k--", linewidth=1.1, label="Orig_Seq")
    ax.loglog(df["Workload"], df["Upg_Seq"], color="#7570b3", linewidth=1.2, label="Upg_Seq")
    ax.loglog(df["Workload"], df["Upg_Par"], color="#1b9e77", linewidth=1.4, label="Upg_Par (AVX2)")
    ax.loglog(df["Workload"], df["Upg_GPU"], color="#d95f02", linewidth=1.4, label="Upg_GPU (CUDA)")

    saddle = 20511 if flt == "lkf" else 598
    ax.axvline(saddle, color="red", linestyle=":", linewidth=1.1, label=f"Saddle (N~{saddle:,})")
    ax.set_xlabel("Workload Batch Size (N)")
    ax.set_ylabel("Latency (ms, log)")
    ax.set_title(f"{BENCH_LABELS[bench]} ({flt.upper()}) - Scaling & Saddle Point")
    ax.grid(True, which="both", linestyle="--", alpha=0.35)
    ax.legend(ncol=2, loc="upper left")
    fig.savefig(os.path.join(OUT_DIR, f"fig_saddle_{bench}_{flt}.png"))
    plt.close(fig)

def plot_speedup_envelope(all_dfs, flt):
    mins, avgs, maxs = [], [], []
    for b in BENCHMARKS:
        df = all_dfs[(b, flt)]
        spd = df["Faster_Seq"].astype(str).str.replace("x", "", regex=False).astype(float)
        mins.append(spd.min())
        avgs.append(spd.mean())
        maxs.append(spd.max())

    x = np.arange(len(BENCHMARKS))
    w = 0.25
    fig, ax = plt.subplots(figsize=(5.6, 2.8))
    r1 = ax.bar(x - w, mins, w, label="Min Guaranteed Speedup", color="#74add1", edgecolor="black", linewidth=0.4)
    r2 = ax.bar(x, avgs, w, label="Average Expected Speedup", color="#fdae61", edgecolor="black", linewidth=0.4)
    r3 = ax.bar(x + w, maxs, w, label="Max Peak Speedup", color="#d73027", edgecolor="black", linewidth=0.4)

    for rects in [r1, r2, r3]:
        for rect in rects:
            h = rect.get_height()
            ax.annotate(f"{h:.2f}x", xy=(rect.get_x() + rect.get_width()/2, h),
                        xytext=(0, 2), textcoords="offset points", ha="center", va="bottom", fontsize=6.5)

    ax.set_xticks(x)
    ax.set_xticklabels([BENCH_LABELS[b] for b in BENCHMARKS])
    ax.set_ylabel("Speedup Over Orig_Seq (x)")
    ax.set_title(f"{flt.upper()} Adaptive Speedup Envelope (Min / Avg / Max Across All Scales)")
    ax.set_ylim(0, max(maxs) * 1.18)
    ax.grid(axis="y", linestyle="--", alpha=0.4)
    ax.legend(loc="upper right")
    fig.savefig(os.path.join(OUT_DIR, f"fig_speedup_envelope_{flt}.png"))
    plt.close(fig)

def plot_accuracy_bars(acc_dict, flt):
    datasets = ["KITTI 3D", "MOT17", "MOT20", "nuScenes 3D"]
    stages = ["Orig_Seq", "Orig_Par", "Orig_GPU", "Upg_Seq", "Upg_Par", "Upg_GPU"]
    colors = ["#8c969e", "#5c768d", "#2b5c8f", "#66c2a5", "#1b9e77", "#006d2c"]

    x = np.arange(len(datasets))
    w = 0.13
    fig, ax = plt.subplots(figsize=(5.8, 2.8))
    for i, (st, c) in enumerate(zip(stages, colors)):
        vals = [acc_dict[d][st] for d in datasets]
        bars = ax.bar(x + (i - 2.5) * w, vals, w, label=st, color=c, edgecolor="black", linewidth=0.35)
        for b in bars:
            h = b.get_height()
            ax.annotate(f"{h:.2f}", xy=(b.get_x() + b.get_width()/2, h),
                        xytext=(0, 2), textcoords="offset points", ha="center", va="bottom", fontsize=5.5, rotation=90)

    ax.set_xticks(x)
    ax.set_xticklabels(datasets)
    ax.set_ylim(90.0, 101.8)
    ax.set_ylabel("Average Hit Accuracy (%)")
    ax.set_title(f"{flt.upper()} Tracking Accuracy Across Execution Stages and Datasets")
    ax.grid(axis="y", linestyle="--", alpha=0.4)
    ax.legend(ncol=3, loc="lower right")
    fig.savefig(os.path.join(OUT_DIR, f"fig_accuracy_stages_{flt}.png"))
    plt.close(fig)

if __name__ == "__main__":
    loaded_dfs = {}
    for b in BENCHMARKS:
        for flt in ["lkf", "ekf"]:
            csv_path = find_csv(b, flt)
            if csv_path:
                df = pd.read_csv(csv_path)
                df.columns = [c.strip() for c in df.columns]
                loaded_dfs[(b, flt)] = df
                plot_timing_bars(df, b, flt)
                plot_saddle_curves(df, b, flt)
                print(f"[OK] {b.upper()} {flt.upper()} <- {csv_path}")
            else:
                print(f"[MISSING] Could not find CSV for {b} {flt}")

    for flt in ["lkf", "ekf"]:
        if all((b, flt) in loaded_dfs for b in BENCHMARKS):
            plot_speedup_envelope(loaded_dfs, flt)

    acc_lkf = {
        "KITTI 3D":    {"Orig_Seq": 93.79, "Orig_Par": 93.79, "Orig_GPU": 93.79, "Upg_Seq": 95.67, "Upg_Par": 95.67, "Upg_GPU": 95.67},
        "MOT17":       {"Orig_Seq": 100.00, "Orig_Par": 100.00, "Orig_GPU": 100.00, "Upg_Seq": 100.00, "Upg_Par": 100.00, "Upg_GPU": 100.00},
        "MOT20":       {"Orig_Seq": 99.97, "Orig_Par": 99.97, "Orig_GPU": 99.97, "Upg_Seq": 99.99, "Upg_Par": 99.99, "Upg_GPU": 99.99},
        "nuScenes 3D": {"Orig_Seq": 100.00, "Orig_Par": 100.00, "Orig_GPU": 100.00, "Upg_Seq": 100.00, "Upg_Par": 100.00, "Upg_GPU": 100.00},
    }
    acc_ekf = {
        "KITTI 3D":    {"Orig_Seq": 93.39, "Orig_Par": 93.39, "Orig_GPU": 93.39, "Upg_Seq": 95.05, "Upg_Par": 95.05, "Upg_GPU": 95.05},
        "MOT17":       {"Orig_Seq": 100.00, "Orig_Par": 100.00, "Orig_GPU": 100.00, "Upg_Seq": 100.00, "Upg_Par": 100.00, "Upg_GPU": 100.00},
        "MOT20":       {"Orig_Seq": 99.97, "Orig_Par": 99.97, "Orig_GPU": 99.97, "Upg_Seq": 99.99, "Upg_Par": 99.99, "Upg_GPU": 99.99},
        "nuScenes 3D": {"Orig_Seq": 100.00, "Orig_Par": 100.00, "Orig_GPU": 100.00, "Upg_Seq": 100.00, "Upg_Par": 100.00, "Upg_GPU": 100.00},
    }
    plot_accuracy_bars(acc_lkf, "lkf")
    plot_accuracy_bars(acc_ekf, "ekf")
    print(f"\nDone! Clean PNG set saved in {OUT_DIR}/ ({len(os.listdir(OUT_DIR))} files).")
