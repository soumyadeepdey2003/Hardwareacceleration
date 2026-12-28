#!/usr/bin/env python3
"""
Generate Section 6.3 (Phase 3 / ZCU102 SoC) publication plots (50 data-backed figures,
plus optional real-time frame trace if FPGA/FPGA_result/tracking_frames/ contains CSV data).

Sources (read-only):
  - FPGA/FPGA_result/csv/stage3_master_proof/table01..table18_*.csv
  - FPGA/FPGA_result/raw_board_logs/stage1_pl_dataline_telemetry.csv
  - FPGA/FPGA_result/raw_board_logs/stage2_permutations_telemetry.csv
  - FPGA/FPGA_result/raw_board_logs/stage3_master_proof_telemetry.csv

Outputs:
  - FPGA/FPGA_result/plots/phase3_master_plots/*.png
  - FPGA/FPGA_result/reports/section63_verified_stats.txt
"""

from pathlib import Path
import re
import numpy as np
import pandas as pd
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import matplotlib.ticker as ticker


# ---------------------------------------------------------------------------
# Paths & Styling
# ---------------------------------------------------------------------------
ROOT = Path(".")
CSV_DIR = ROOT / "FPGA" / "FPGA_result" / "csv" / "stage3_master_proof"
RAW_DIR = ROOT / "FPGA" / "FPGA_result" / "raw_board_logs"
FRAMES_DIR = ROOT / "FPGA" / "FPGA_result" / "tracking_frames"
OUT_DIR = ROOT / "FPGA" / "FPGA_result" / "plots" / "phase3_master_plots"
REPORT_DIR = ROOT / "FPGA" / "FPGA_result" / "reports"

OUT_DIR.mkdir(parents=True, exist_ok=True)
REPORT_DIR.mkdir(parents=True, exist_ok=True)

plt.rcParams.update({
    "figure.dpi": 150,
    "savefig.dpi": 300,
    "savefig.bbox": "tight",
    "font.family": "DejaVu Sans",
    "font.size": 9.5,
    "axes.titlesize": 11,
    "axes.titleweight": "bold",
    "axes.labelsize": 10,
    "legend.fontsize": 8,
    "axes.grid": True,
    "grid.alpha": 0.3,
    "grid.linestyle": "--",
    "axes.spines.top": False,
    "axes.spines.right": False,
})

C = {
    "orig_cpu_seq": "#7f7f7f",
    "orig_cpu_par": "#1f77b4",
    "orig_gpu":     "#ff7f0e",
    "orig_fpga":    "#9467bd",
    "orig_tri":     "#8c564b",
    "upg_cpu_seq":  "#333333",
    "upg_cpu_par":  "#17becf",
    "upg_gpu":      "#d62728",
    "upg_fpga":     "#2ca02c",
    "upg_tri":      "#0b3d91",
    "bw32":         "#9467bd",
    "bw64":         "#ff7f0e",
    "bw128":        "#1f77b4",
    "bw256":        "#2ca02c",
}

WORKLOAD_TABLES = [
    ("gen",      "Generalized", "lkf", "table01_generalized_lkf_32_to_10crore.csv"),
    ("gen",      "Generalized", "ekf", "table02_generalized_ekf_32_to_10crore.csv"),
    ("kitti",    "KITTI 3D",    "lkf", "table03_kitti_3d_lkf_workload.csv"),
    ("kitti",    "KITTI 3D",    "ekf", "table04_kitti_3d_ekf_workload.csv"),
    ("mot17",    "MOT17",       "lkf", "table05_mot17_lkf_workload.csv"),
    ("mot17",    "MOT17",       "ekf", "table06_mot17_ekf_workload.csv"),
    ("mot20",    "MOT20",       "lkf", "table07_mot20_lkf_workload.csv"),
    ("mot20",    "MOT20",       "ekf", "table08_mot20_ekf_workload.csv"),
    ("nuscenes", "nuScenes 3D", "lkf", "table09_nuscenes_3d_lkf_workload.csv"),
    ("nuscenes", "nuScenes 3D", "ekf", "table10_nuscenes_3d_ekf_workload.csv"),
]

ACCURACY_TABLES = [
    ("KITTI 3D",    "lkf", "table11_kitti_3d_lkf_accuracy.csv"),
    ("KITTI 3D",    "ekf", "table12_kitti_3d_ekf_accuracy.csv"),
    ("MOT17",       "lkf", "table13_mot17_lkf_accuracy.csv"),
    ("MOT17",       "ekf", "table14_mot17_ekf_accuracy.csv"),
    ("MOT20",       "lkf", "table15_mot20_lkf_accuracy.csv"),
    ("MOT20",       "ekf", "table16_mot20_ekf_accuracy.csv"),
    ("nuScenes 3D", "lkf", "table17_nuscenes_3d_lkf_accuracy.csv"),
    ("nuScenes 3D", "ekf", "table18_nuscenes_3d_ekf_accuracy.csv"),
]


# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------
def parse_num(val):
    if pd.isna(val):
        return np.nan
    s = str(val).strip().replace(",", "")
    if s in ("", "-", "N/A", "nan", "NaN", "None"):
        return np.nan
    s = re.sub(r"[xX%]$", "", s).strip()
    try:
        return float(s)
    except ValueError:
        m = re.match(r"^([0-9.]+)\s*(cr|crore)$", s, flags=re.I)
        if m:
            return float(m.group(1)) * 1e7
        return np.nan


def fmt_n(n):
    n = float(n)
    if n >= 1e7:
        v = n / 1e7
        return f"{v:.1f}Cr" if abs(v - round(v)) > 0.05 else f"{int(round(v))}Cr"
    if n >= 1e6:
        v = n / 1e6
        return f"{v:.1f}M" if abs(v - round(v)) > 0.05 else f"{int(round(v))}M"
    if n >= 1e3:
        v = n / 1e3
        return f"{v:.1f}K" if abs(v - round(v)) > 0.05 else f"{int(round(v))}K"
    return f"{int(round(n))}"


def clean_workload_df(df):
    df = df.copy()
    df.columns = [c.strip() for c in df.columns]
    df["_N"] = df["Workload"].apply(parse_num)
    df = df[df["_N"].notna() & (df["_N"] > 0)].copy()
    df = df.sort_values("_N").reset_index(drop=True)
    text_cols = {"Workload", "Backend", "Active_Backend", "Filter", "Variant", "Dataset", "Sequence"}
    for col in df.columns:
        if col not in text_cols:
            df[col] = df[col].apply(parse_num)
    return df


def find_crossover(x, y1, y2):
    mask = np.isfinite(x) & np.isfinite(y1) & np.isfinite(y2) & (x > 0) & (y1 > 0) & (y2 > 0)
    xv, a, b = x[mask], y1[mask], y2[mask]
    diff = b - a
    for i in range(len(diff) - 1):
        if diff[i] > 0 and diff[i + 1] <= 0:
            t = diff[i] / (diff[i] - diff[i + 1])
            xc = 10 ** (np.log10(xv[i]) + t * (np.log10(xv[i + 1]) - np.log10(xv[i])))
            yc = 10 ** (np.log10(a[i]) + t * (np.log10(a[i + 1]) - np.log10(a[i])))
            return xc, yc
    return None


def sample_indices(n_rows, max_bars=8):
    if n_rows <= max_bars:
        return np.arange(n_rows)
    return np.unique(np.round(np.linspace(0, n_rows - 1, max_bars)).astype(int))


def save_fig(fig, filename, saved_list):
    path = OUT_DIR / filename
    fig.savefig(path, dpi=300, bbox_inches="tight", facecolor="white")
    plt.close(fig)
    saved_list.append(path.name)


def format_log_x(ax):
    ax.set_xscale("log")
    ax.xaxis.set_major_formatter(ticker.FuncFormatter(lambda v, pos: fmt_n(v) if v > 0 else ""))


def format_log_y(ax, unit="ms"):
    ax.set_yscale("log")
    ax.yaxis.set_major_formatter(ticker.FuncFormatter(
        lambda v, pos: f"{v:g}" if 1e-4 <= v < 1e5 else f"{v:.0e}"
    ))
    ax.set_ylabel(f"Execution Time ({unit})" if unit else "Value")


# ---------------------------------------------------------------------------
# Group A: Section 6.1 Mirror Plots (34 guaranteed + 1 conditional frame trace)
# ---------------------------------------------------------------------------
def plot_saddle(df, bench_key, bench_lbl, flt, saved, stats_lines):
    fig, ax = plt.subplots(figsize=(8.6, 5.2))
    x = df["_N"].to_numpy(dtype=float)

    series = [
        ("Orig_CPU_Seq",   "Orig CPU Seq",   C["orig_cpu_seq"], ":",  "o", 1.5),
        ("Orig_CPU_Par4",  "Orig CPU Par4",  C["orig_cpu_par"], "--", "s", 1.7),
        ("Orig_GPU",       "Orig PS GPU",    C["orig_gpu"],     "--", "^", 1.6),
        ("Orig_FPGA",      "Orig PL FPGA",   C["orig_fpga"],    "--", "D", 1.7),
        ("Orig_Adapt_Tri", "Orig Adapt Tri", C["orig_tri"],     "-.", "v", 1.8),
        ("Upg_CPU_Par4",   "Upg CPU Par4",   C["upg_cpu_par"],  "-",  "s", 1.7),
        ("Upg_GPU",        "Upg PS GPU",     C["upg_gpu"],      "-",  "^", 1.7),
        ("Upg_FPGA",       "Upg PL FPGA",    C["upg_fpga"],     "-",  "D", 1.9),
        ("Upg_Adapt_Tri",  "Upg Adapt Tri",  C["upg_tri"],      "-",  "*", 2.3),
    ]

    for col, label, color, ls, mk, lw in series:
        if col not in df.columns:
            continue
        y = df[col].to_numpy(dtype=float)
        m = np.isfinite(y) & (y > 0)
        if np.any(m):
            ax.plot(x[m], y[m], color=color, linestyle=ls, marker=mk,
                    markersize=4.2, linewidth=lw, label=label, alpha=0.92)

    notes = []
    if "Upg_CPU_Par4" in df.columns and "Upg_FPGA" in df.columns:
        cp = find_crossover(x, df["Upg_CPU_Par4"].to_numpy(float), df["Upg_FPGA"].to_numpy(float))
        if cp:
            xc, yc = cp
            ax.scatter([xc], [yc], s=110, color=C["upg_fpga"], edgecolor="black", zorder=7)
            ax.annotate(f"FPGA < CPU\nN≈{fmt_n(xc)}", xy=(xc, yc),
                        xytext=(12, -26), textcoords="offset points",
                        fontsize=7.6, fontweight="bold",
                        bbox=dict(boxstyle="round,pad=0.25", fc="#eefbe8", ec=C["upg_fpga"], lw=0.9),
                        arrowprops=dict(arrowstyle="->", color=C["upg_fpga"], lw=0.9))
            notes.append(f"Upg FPGA<CPU_Par4 at N≈{fmt_n(xc)} ({yc:.4g} ms)")

    if "Orig_CPU_Par4" in df.columns and "Orig_FPGA" in df.columns:
        cp_orig = find_crossover(x, df["Orig_CPU_Par4"].to_numpy(float), df["Orig_FPGA"].to_numpy(float))
        if cp_orig:
            xc, yc = cp_orig
            ax.scatter([xc], [yc], s=95, color=C["orig_fpga"], edgecolor="black", zorder=6)
            notes.append(f"Orig FPGA<CPU_Par4 at N≈{fmt_n(xc)} ({yc:.4g} ms)")

    if "Upg_CPU_Par4" in df.columns and "Upg_GPU" in df.columns:
        cp_g = find_crossover(x, df["Upg_CPU_Par4"].to_numpy(float), df["Upg_GPU"].to_numpy(float))
        if cp_g:
            xc, yc = cp_g
            notes.append(f"Upg GPU<CPU_Par4 at N≈{fmt_n(xc)} ({yc:.4g} ms)")

    stats_lines.append(f"  [Saddle {bench_lbl} {flt.upper()}] " + ("; ".join(notes) if notes else "no sign-change crossover detected in range"))

    format_log_x(ax)
    format_log_y(ax, "ms")
    ax.set_xlabel("Workload Size (Objects, N)")
    ax.set_title(f"Phase 3 ZCU102 Scaling & Saddle Points — {bench_lbl} ({flt.upper()})")
    ax.legend(ncol=3, loc="upper left", frameon=True, framealpha=0.92)
    fig.tight_layout()
    save_fig(fig, f"fig_p3_saddle_{bench_key}_{flt}.png", saved)


def plot_time_stages(df, bench_key, bench_lbl, flt, saved):
    idx = sample_indices(len(df), max_bars=8)
    sub = df.iloc[idx].reset_index(drop=True)
    x_lbls = [fmt_n(n) for n in sub["_N"]]

    cols = [
        ("Orig_CPU_Seq",  "Orig CPU Seq",  C["orig_cpu_seq"]),
        ("Orig_CPU_Par4", "Orig CPU Par4", C["orig_cpu_par"]),
        ("Orig_GPU",      "Orig PS GPU",   C["orig_gpu"]),
        ("Orig_FPGA",     "Orig PL FPGA",  C["orig_fpga"]),
        ("Upg_CPU_Seq",   "Upg CPU Seq",   C["upg_cpu_seq"]),
        ("Upg_CPU_Par4",  "Upg CPU Par4",  C["upg_cpu_par"]),
        ("Upg_GPU",       "Upg PS GPU",    C["upg_gpu"]),
        ("Upg_FPGA",      "Upg PL FPGA",   C["upg_fpga"]),
    ]
    cols = [(c, l, clr) for (c, l, clr) in cols if c in sub.columns]

    fig, ax = plt.subplots(figsize=(10.2, 5.1))
    pos = np.arange(len(sub))
    width = 0.84 / max(len(cols), 1)
    for k, (col, label, color) in enumerate(cols):
        y = np.where(sub[col].to_numpy(float) > 0, sub[col].to_numpy(float), np.nan)
        offset = (k - (len(cols) - 1) / 2.0) * width
        ax.bar(pos + offset, y, width=width * 0.94, color=color, label=label, edgecolor="white", linewidth=0.3)

    ax.set_xticks(pos)
    ax.set_xticklabels(x_lbls)
    format_log_y(ax, "ms")
    ax.set_xlabel("Representative Workload Tiers (Objects, N)")
    ax.set_title(f"Phase 3 ZCU102 Standalone Stage Timing — {bench_lbl} ({flt.upper()})")
    ax.legend(ncol=4, loc="upper left", frameon=True, framealpha=0.92)
    fig.tight_layout()
    save_fig(fig, f"fig_p3_time_stages_{bench_key}_{flt}.png", saved)


def plot_time_adapt(df, bench_key, bench_lbl, flt, saved):
    idx = sample_indices(len(df), max_bars=8)
    sub = df.iloc[idx].reset_index(drop=True)
    x_lbls = [fmt_n(n) for n in sub["_N"]]

    cols = [
        ("Orig_Adapt_CPU_GPU",  "Orig Adapt CPU+GPU",  "#ffbb78"),
        ("Orig_Adapt_CPU_FPGA", "Orig Adapt CPU+FPGA", "#c5b0d5"),
        ("Orig_Adapt_Tri",      "Orig Adapt Tri",      C["orig_tri"]),
        ("Upg_Adapt_CPU_GPU",   "Upg Adapt CPU+GPU",   "#ff7f0e"),
        ("Upg_Adapt_CPU_FPGA",  "Upg Adapt CPU+FPGA",  "#9467bd"),
        ("Upg_Adapt_GPU_FPGA",  "Upg Adapt GPU+FPGA",  "#2ca02c"),
        ("Upg_Adapt_Tri",       "Upg Adapt Tri",       C["upg_tri"]),
    ]
    cols = [(c, l, clr) for (c, l, clr) in cols if c in sub.columns]

    fig, ax = plt.subplots(figsize=(10.2, 5.1))
    pos = np.arange(len(sub))
    width = 0.84 / max(len(cols), 1)
    for k, (col, label, color) in enumerate(cols):
        y = np.where(sub[col].to_numpy(float) > 0, sub[col].to_numpy(float), np.nan)
        offset = (k - (len(cols) - 1) / 2.0) * width
        ax.bar(pos + offset, y, width=width * 0.94, color=color, label=label, edgecolor="white", linewidth=0.3)

    ax.set_xticks(pos)
    ax.set_xticklabels(x_lbls)
    format_log_y(ax, "ms")
    ax.set_xlabel("Representative Workload Tiers (Objects, N)")
    ax.set_title(f"Phase 3 ZCU102 Adaptive Dispatcher Timing — {bench_lbl} ({flt.upper()})")
    ax.legend(ncol=4, loc="upper left", frameon=True, framealpha=0.92)
    fig.tight_layout()
    save_fig(fig, f"fig_p3_time_adapt_{bench_key}_{flt}.png", saved)


def plot_speedup_envelope(bench_dfs, flt, saved, stats_lines):
    labels, seq_min, seq_avg, seq_max = [], [], [], []
    tri_min, tri_avg, tri_max = [], [], []
    for bench_lbl, df in bench_dfs:
        labels.append(bench_lbl)
        if "Speedup_vs_OrigSeq" in df.columns and df["Speedup_vs_OrigSeq"].notna().any():
            s = df["Speedup_vs_OrigSeq"].dropna()
            seq_min.append(s.min()); seq_avg.append(s.mean()); seq_max.append(s.max())
            stats_lines.append(f"  [Speedup vs OrigSeq {bench_lbl} {flt.upper()}] min={s.min():.2f}x avg={s.mean():.2f}x max={s.max():.2f}x")
        else:
            seq_min.append(np.nan); seq_avg.append(np.nan); seq_max.append(np.nan)
        if "Speedup_vs_OrigTri" in df.columns and df["Speedup_vs_OrigTri"].notna().any():
            t = df["Speedup_vs_OrigTri"].dropna()
            tri_min.append(t.min()); tri_avg.append(t.mean()); tri_max.append(t.max())
            stats_lines.append(f"  [Speedup vs OrigTri {bench_lbl} {flt.upper()}] min={t.min():.2f}x avg={t.mean():.2f}x max={t.max():.2f}x")
        else:
            tri_min.append(np.nan); tri_avg.append(np.nan); tri_max.append(np.nan)

    fig, axes = plt.subplots(1, 2, figsize=(11.6, 4.7))
    pos = np.arange(len(labels))
    for ax, mn, av, mx, title, clr in [
        (axes[0], seq_min, seq_avg, seq_max, f"Upg Adapt Tri vs Orig CPU Seq ({flt.upper()})", C["upg_tri"]),
        (axes[1], tri_min, tri_avg, tri_max, f"Upg Adapt Tri vs Orig Adapt Tri ({flt.upper()})", C["upg_fpga"]),
    ]:
        mn, av, mx = np.array(mn, float), np.array(av, float), np.array(mx, float)
        lo = np.where(np.isfinite(av - mn), np.maximum(0, av - mn), 0.0)
        hi = np.where(np.isfinite(mx - av), np.maximum(0, mx - av), 0.0)
        bars = ax.bar(pos, np.nan_to_num(av, nan=0.0), color=clr, width=0.58, alpha=0.88,
                      edgecolor="black", linewidth=0.5, label="Mean Speedup")
        ax.errorbar(pos, np.nan_to_num(av, nan=0.0), yerr=np.vstack([lo, hi]), fmt="none",
                    ecolor="black", elinewidth=1.3, capsize=5, label="Min–Max Envelope")
        ax.axhline(1.0, color="#d62728", linestyle="--", linewidth=1.0, label="1.0× Parity")
        top_max = np.nanmax(mx) if np.isfinite(mx).any() else 1.0
        ax.set_ylim(0, max(top_max * 1.24, 1.3))
        for b, mxv, avv in zip(bars, mx, av):
            if np.isfinite(avv):
                y_txt = (mxv if np.isfinite(mxv) else avv) + top_max * 0.03
                ax.text(b.get_x() + b.get_width() / 2, y_txt,
                        f"avg {avv:.2f}×\nmax {mxv:.2f}×", ha="center", va="bottom", fontsize=7.3)
        ax.set_xticks(pos)
        ax.set_xticklabels(labels, rotation=15, ha="right")
        ax.set_ylabel("Speedup (×)")
        ax.set_title(title)
        ax.legend(loc="upper left", fontsize=7.6)

    fig.suptitle(f"Phase 3 ZCU102 Min / Avg / Max Speedup Envelopes — {flt.upper()}", fontweight="bold", y=1.02)
    fig.tight_layout()
    save_fig(fig, f"fig_p3_speedup_envelope_{flt}.png", saved)


def plot_accuracy_stages(acc_dfs, flt, saved, stats_lines):
    all_df = pd.concat(acc_dfs, ignore_index=True)
    seq_col = all_df["Sequence"].astype(str)
    all_df = all_df[~seq_col.str.lower().isin(["avg", "average", "mean", "total", "overall"])].reset_index(drop=True)
    for col in ("Orig_Acc_%", "Upg_Acc_%", "Orig_RMSE", "Upg_RMSE", "Acc_Gain_%"):
        if col in all_df.columns:
            all_df[col] = all_df[col].apply(parse_num)

    labels = [f"{r['Dataset']}\n{r['Sequence']}" for _, r in all_df.iterrows()]
    pos = np.arange(len(all_df))
    w = 0.38

    fig, axes = plt.subplots(2, 1, figsize=(max(10.5, len(all_df) * 0.95), 7.8), sharex=True)

    ax = axes[0]
    ax.bar(pos - w / 2, all_df["Orig_Acc_%"], width=w, color=C["orig_cpu_par"], label="Original Baseline", edgecolor="white")
    ax.bar(pos + w / 2, all_df["Upg_Acc_%"],  width=w, color=C["upg_fpga"],     label="Upgraded Lightweight (ZCU102)", edgecolor="white")
    acc_vals = all_df[["Orig_Acc_%", "Upg_Acc_%"]].to_numpy(float)
    ymin = max(0, np.nanmin(acc_vals) - 5)
    ax.set_ylim(ymin, min(102, np.nanmax(acc_vals) + 4.5))
    for i, r in all_df.iterrows():
        gain = r["Upg_Acc_%"] - r["Orig_Acc_%"]
        if np.isfinite(gain):
            ax.text(i + w / 2, r["Upg_Acc_%"] + 0.35, f"{gain:+.2f}%",
                    ha="center", va="bottom", fontsize=7.0, color="#196f3d", fontweight="bold")
    ax.set_ylabel("Tracking Accuracy (%)")
    ax.set_title(f"Phase 3 ZCU102 Cross-Dataset Tracking Accuracy & RMSE — {flt.upper()}")
    ax.legend(loc="lower right")

    ax = axes[1]
    ax.bar(pos - w / 2, all_df["Orig_RMSE"], width=w, color=C["orig_gpu"], label="Original Baseline RMSE", edgecolor="white")
    ax.bar(pos + w / 2, all_df["Upg_RMSE"],  width=w, color=C["upg_tri"],  label="Upgraded Lightweight RMSE", edgecolor="white")
    ax.set_ylabel("Position RMSE (lower is better)")
    ax.set_xticks(pos)
    ax.set_xticklabels(labels, rotation=22, ha="right", fontsize=8)
    ax.legend(loc="upper right")

    for ds, grp in all_df.groupby("Dataset"):
        stats_lines.append(
            f"  [Accuracy {ds} {flt.upper()}] n_seq={len(grp)}, "
            f"Orig_Acc={grp['Orig_Acc_%'].mean():.2f}%, Upg_Acc={grp['Upg_Acc_%'].mean():.2f}%, "
            f"delta={grp['Upg_Acc_%'].mean()-grp['Orig_Acc_%'].mean():+.2f}%, "
            f"Orig_RMSE={grp['Orig_RMSE'].mean():.4f}, Upg_RMSE={grp['Upg_RMSE'].mean():.4f}"
        )

    fig.tight_layout()
    save_fig(fig, f"fig_p3_accuracy_stages_{flt}.png", saved)


# ---------------------------------------------------------------------------
# Group B: ZCU102 Hardware-Specific Plots (16 plots)
# ---------------------------------------------------------------------------
def plot_stage1_suite(s1_df, saved, stats_lines):
    s1_df = s1_df.copy()
    s1_df.columns = [c.strip() for c in s1_df.columns]
    for col in ("DataLine_Bits", "Lanes", "Workload", "Orig_PL_ms", "Upg_PL_Core_ms",
                "DMA_Transfer_ms", "Upg_PL_Total_ms", "Bandwidth_GBs",
                "Throughput_Mobj_s", "Speedup_vs_OrigPL"):
        s1_df[col] = s1_df[col].apply(parse_num)

    bw_palette = {32: C["bw32"], 64: C["bw64"], 128: C["bw128"], 256: C["bw256"]}
    widths = sorted(s1_df["DataLine_Bits"].dropna().unique().astype(int).tolist())

    for flt in ("LKF", "EKF"):
        sub_f = s1_df[s1_df["Filter"].str.upper() == flt].copy()
        if sub_f.empty:
            continue
        fkey = flt.lower()

        # 1. Latency
        fig, ax = plt.subplots(figsize=(8.6, 5.0))
        for bw in widths:
            g = sub_f[sub_f["DataLine_Bits"] == bw].sort_values("Workload")
            clr = bw_palette.get(bw, "#333333")
            ax.plot(g["Workload"], g["Orig_PL_ms"], linestyle="--", marker="o", markersize=3.5,
                    color=clr, alpha=0.55, label=f"Orig PL ({bw}-bit)")
            ax.plot(g["Workload"], g["Upg_PL_Total_ms"], linestyle="-", marker="s", markersize=4.0,
                    color=clr, linewidth=1.9, label=f"Upg PL Total ({bw}-bit)")
        format_log_x(ax); format_log_y(ax, "ms")
        ax.set_xlabel("Workload Size (Objects, N)")
        ax.set_title(f"Stage 1 Pure PL Latency Scaling (32–256-bit) — {flt}")
        ax.legend(ncol=2, fontsize=7.5, loc="upper left")
        fig.tight_layout()
        save_fig(fig, f"fig_p3_s1_latency_{fkey}.png", saved)

        # 2. Bandwidth
        fig, ax = plt.subplots(figsize=(8.6, 4.9))
        for bw in widths:
            g = sub_f[sub_f["DataLine_Bits"] == bw].sort_values("Workload")
            ax.plot(g["Workload"], g["Bandwidth_GBs"], marker="o", markersize=4.0,
                    color=bw_palette.get(bw, "#333333"), linewidth=1.9, label=f"{bw}-bit AXI-Stream")
        format_log_x(ax)
        ax.set_xlabel("Workload Size (Objects, N)")
        ax.set_ylabel("Effective Bandwidth (GB/s)")
        ax.set_title(f"Stage 1 Pure PL Effective Bandwidth — {flt}")
        ax.legend(loc="upper left")
        fig.tight_layout()
        save_fig(fig, f"fig_p3_s1_bandwidth_{fkey}.png", saved)

        # 3. Throughput
        fig, ax = plt.subplots(figsize=(8.6, 4.9))
        for bw in widths:
            g = sub_f[sub_f["DataLine_Bits"] == bw].sort_values("Workload")
            ax.plot(g["Workload"], g["Throughput_Mobj_s"], marker="^", markersize=4.0,
                    color=bw_palette.get(bw, "#333333"), linewidth=1.9, label=f"{bw}-bit AXI-Stream")
        format_log_x(ax)
        ax.set_xlabel("Workload Size (Objects, N)")
        ax.set_ylabel("Throughput (Million Objects/s)")
        ax.set_title(f"Stage 1 Pure PL Throughput Scaling — {flt}")
        ax.legend(loc="upper left")
        fig.tight_layout()
        save_fig(fig, f"fig_p3_s1_throughput_{fkey}.png", saved)

        # 4. Speedup vs Orig PL
        fig, ax = plt.subplots(figsize=(8.6, 4.9))
        for bw in widths:
            g = sub_f[sub_f["DataLine_Bits"] == bw].sort_values("Workload")
            ax.plot(g["Workload"], g["Speedup_vs_OrigPL"], marker="D", markersize=3.8,
                    color=bw_palette.get(bw, "#333333"), linewidth=1.9, label=f"{bw}-bit AXI-Stream")
            stats_lines.append(
                f"  [Stage1 {flt} {bw}-bit] max_BW={g['Bandwidth_GBs'].max():.2f} GB/s, "
                f"max_Tput={g['Throughput_Mobj_s'].max():.2f} Mobj/s, "
                f"max_Speedup={g['Speedup_vs_OrigPL'].max():.2f}x"
            )
        ax.axhline(1.0, color="#d62728", linestyle="--", linewidth=1.0, label="1.0× Parity")
        format_log_x(ax)
        ax.set_xlabel("Workload Size (Objects, N)")
        ax.set_ylabel("Speedup vs Original PL (×)")
        ax.set_title(f"Stage 1 Upgraded PL Speedup vs Original PL — {flt}")
        ax.legend(loc="best")
        fig.tight_layout()
        save_fig(fig, f"fig_p3_s1_speedup_{fkey}.png", saved)

        # 5. DMA Transfer vs PL Core Split (128-bit reference)
        ref_bw = 128 if 128 in widths else widths[-1]
        g = sub_f[sub_f["DataLine_Bits"] == ref_bw].sort_values("Workload").reset_index(drop=True)
        idx = sample_indices(len(g), max_bars=12)
        gs = g.iloc[idx].reset_index(drop=True)
        total = np.maximum(gs["DMA_Transfer_ms"] + gs["Upg_PL_Core_ms"], 1e-12)
        dma_pct = 100.0 * gs["DMA_Transfer_ms"] / total
        core_pct = 100.0 * gs["Upg_PL_Core_ms"] / total

        fig, ax = plt.subplots(figsize=(9.5, 4.9))
        pos = np.arange(len(gs))
        ax.bar(pos, dma_pct, color="#ff7f0e", width=0.68, label="AXI-DMA Transfer (%)")
        ax.bar(pos, core_pct, bottom=dma_pct, color="#2ca02c", width=0.68, label="PL Core Compute (%)")
        ax.set_xticks(pos)
        ax.set_xticklabels([fmt_n(n) for n in gs["Workload"]], rotation=25, ha="right")
        ax.set_ylim(0, 108)
        ax.set_xlabel("Workload Size (Objects, N)")
        ax.set_ylabel("Share of Total PL Latency (%)")
        ax.set_title(f"Stage 1 DMA Transfer vs. PL Core Compute Split ({ref_bw}-bit) — {flt}")
        ax.legend(loc="upper right")
        fig.tight_layout()
        save_fig(fig, f"fig_p3_s1_dma_vs_core_{fkey}.png", saved)
        stats_lines.append(
            f"  [Stage1 DMA Share {flt} {ref_bw}-bit] min={dma_pct.min():.1f}%, max={dma_pct.max():.1f}%"
        )


def plot_stage2_suite(s2_df, saved):
    s2_df = s2_df.copy()
    s2_df.columns = [c.strip() for c in s2_df.columns]
    cols = [
        ("CPU_Seq_ms",        "CPU Seq",           C["orig_cpu_seq"], ":",  "o"),
        ("CPU_Par4_ms",       "CPU Par4",          C["orig_cpu_par"], "--", "s"),
        ("PS_GPU_ms",         "PS GPU (Mali)",     C["orig_gpu"],     "--", "^"),
        ("PL_FPGA_128b_ms",   "PL FPGA (128-bit)", C["upg_fpga"],     "-",  "D"),
        ("Fixed_CPU_GPU_ms",  "Fixed CPU+GPU",     "#bcbd22",         "-.", "v"),
        ("Fixed_CPU_FPGA_ms", "Fixed CPU+FPGA",    C["upg_tri"],      "-",  "*"),
        ("Fixed_GPU_FPGA_ms", "Fixed GPU+FPGA",    "#d62728",         "-.", "P"),
    ]
    for col, *_ in cols:
        s2_df[col] = s2_df[col].apply(parse_num)
    s2_df["Workload"] = s2_df["Workload"].apply(parse_num)

    for flt in ("LKF", "EKF"):
        sub_f = s2_df[s2_df["Filter"].str.upper() == flt]
        if sub_f.empty:
            continue
        variants = [v for v in ("Original_Baseline", "Upgraded_Lightweight") if v in sub_f["Variant"].unique()]
        if not variants:
            variants = sorted(sub_f["Variant"].unique().tolist())

        fig, axes = plt.subplots(1, len(variants), figsize=(6.2 * len(variants), 4.9), sharey=True)
        if len(variants) == 1:
            axes = [axes]
        for ax, var in zip(axes, variants):
            g = sub_f[sub_f["Variant"] == var].sort_values("Workload")
            for col, lbl, clr, ls, mk in cols:
                y = g[col].to_numpy(float)
                m = np.isfinite(y) & (y > 0)
                if np.any(m):
                    ax.plot(g["Workload"].to_numpy(float)[m], y[m], color=clr, linestyle=ls,
                            marker=mk, markersize=3.8, linewidth=1.7, label=lbl)
            format_log_x(ax); format_log_y(ax, "ms")
            ax.set_xlabel("Workload Size (Objects, N)")
            ax.set_title(var.replace("_", " "))
        axes[0].legend(ncol=2, fontsize=7.3, loc="upper left")
        fig.suptitle(f"Stage 2 SoC Standalone & Fixed Dual-Engine Permutations — {flt}", fontweight="bold", y=1.02)
        fig.tight_layout()
        save_fig(fig, f"fig_p3_s2_permutations_{flt.lower()}.png", saved)


def plot_stage3_suite(s3_df, saved, stats_lines):
    s3_df = s3_df.copy()
    s3_df.columns = [c.strip() for c in s3_df.columns]
    for col in ("Workload", "W_CPU", "W_GPU", "W_FPGA", "Energy_mJ", "Adapt_Tri_CPU_GPU_FPGA_ms"):
        if col in s3_df.columns:
            s3_df[col] = s3_df[col].apply(parse_num)

    for flt in ("LKF", "EKF"):
        sub_f = s3_df[s3_df["Filter"].str.upper() == flt]
        if sub_f.empty:
            continue
        fkey = flt.lower()
        orig = sub_f[sub_f["Variant"] == "Original_Baseline"].sort_values("Workload")
        upg = sub_f[sub_f["Variant"] == "Upgraded_Lightweight"].sort_values("Workload")

        # 1. Energy (mJ) & Energy Saved (%)
        fig, axes = plt.subplots(1, 2, figsize=(11.4, 4.7))
        ax = axes[0]
        if not orig.empty:
            ax.plot(orig["Workload"], orig["Energy_mJ"], marker="o", color=C["orig_tri"], lw=1.9, label="Original Baseline")
        if not upg.empty:
            ax.plot(upg["Workload"], upg["Energy_mJ"], marker="s", color=C["upg_fpga"], lw=2.0, label="Upgraded Lightweight")
        format_log_x(ax); format_log_y(ax, "mJ")
        ax.set_ylabel("Energy per Batch (mJ)")
        ax.set_xlabel("Workload Size (Objects, N)")
        ax.set_title(f"Tri-Adaptive Energy Consumption ({flt})")
        ax.legend(loc="upper left")

        ax = axes[1]
        if not orig.empty and not upg.empty:
            merged = pd.merge(orig[["Workload", "Energy_mJ"]], upg[["Workload", "Energy_mJ"]],
                              on="Workload", suffixes=("_orig", "_upg")).sort_values("Workload")
            saved_pct = 100.0 * (merged["Energy_mJ_orig"] - merged["Energy_mJ_upg"]) / np.maximum(merged["Energy_mJ_orig"], 1e-12)
            idx = sample_indices(len(merged), max_bars=12)
            ms = merged.iloc[idx].reset_index(drop=True)
            sp = saved_pct.iloc[idx].reset_index(drop=True)
            colors = [C["upg_fpga"] if v >= 0 else "#d62728" for v in sp]
            ax.bar(np.arange(len(ms)), sp, color=colors, width=0.68, edgecolor="white")
            ax.axhline(0, color="black", lw=0.8)
            ax.set_xticks(np.arange(len(ms)))
            ax.set_xticklabels([fmt_n(n) for n in ms["Workload"]], rotation=25, ha="right")
            ax.set_ylabel("Energy Saved (%)")
            ax.set_xlabel("Workload Size (Objects, N)")
            ax.set_title(f"Energy Savings: Upgraded vs Original ({flt})")
            stats_lines.append(
                f"  [Stage3 Energy {flt}] saved_min={saved_pct.min():.2f}%, "
                f"saved_avg={saved_pct.mean():.2f}%, saved_max={saved_pct.max():.2f}%"
            )
        fig.tight_layout()
        save_fig(fig, f"fig_p3_s3_energy_{fkey}.png", saved)

        # 2. Dispatcher Weights (W_CPU, W_GPU, W_FPGA) & Active Backend Share (Orig vs Upg)
        fig, axes = plt.subplots(1, 3, figsize=(14.6, 4.5), gridspec_kw={"width_ratios": [1.55, 1.0, 1.0]})
        ax = axes[0]
        target = upg if not upg.empty else orig
        if not target.empty:
            idx = sample_indices(len(target), max_bars=12)
            ts = target.iloc[idx].reset_index(drop=True)
            pos = np.arange(len(ts))
            wsum = np.maximum(ts["W_CPU"] + ts["W_GPU"] + ts["W_FPGA"], 1e-12)
            wc = 100.0 * ts["W_CPU"] / wsum
            wg = 100.0 * ts["W_GPU"] / wsum
            wf = 100.0 * ts["W_FPGA"] / wsum
            ax.bar(pos, wc, color=C["orig_cpu_par"], width=0.68, label="W_CPU")
            ax.bar(pos, wg, bottom=wc, color=C["orig_gpu"], width=0.68, label="W_GPU")
            ax.bar(pos, wf, bottom=wc + wg, color=C["upg_fpga"], width=0.68, label="W_FPGA")
            ax.set_xticks(pos)
            ax.set_xticklabels([fmt_n(n) for n in ts["Workload"]], rotation=25, ha="right")
            ax.set_ylim(0, 112)
            ax.set_ylabel("Dispatcher Weight Share (%)")
            ax.set_xlabel("Workload Size (Objects, N)")
            ax.set_title(f"Routing Weights — Upgraded ({flt})")
            ax.legend(ncol=3, loc="upper center", fontsize=8)

        for ax, df_var, lbl_var in [(axes[1], orig, "Original"), (axes[2], upg, "Upgraded")]:
            if df_var.empty:
                ax.axis("off")
                continue
            vc = df_var["Active_Backend"].astype(str).value_counts()
            pie_colors = plt.cm.Set2(np.linspace(0, 1, max(len(vc), 1)))
            wedges, texts, autotexts = ax.pie(
                vc.values, labels=vc.index, autopct="%1.1f%%",
                startangle=135, colors=pie_colors, pctdistance=0.72,
                wedgeprops=dict(width=0.45, edgecolor="white")
            )
            for t in texts + autotexts:
                t.set_fontsize(7.6)
            ax.set_title(f"Backend Share — {lbl_var} (n={vc.sum()})")
            stats_lines.append(f"  [Stage3 Backends {flt} {lbl_var}] " + ", ".join(f"{k}={v}" for k, v in vc.items()))

        fig.suptitle(f"Stage 3 Tri-Adaptive Weights & Active Backend Distribution — {flt}", fontweight="bold", y=1.02)
        fig.tight_layout()
        save_fig(fig, f"fig_p3_s3_weights_backend_{fkey}.png", saved)


def maybe_plot_frame_trace(saved, stats_lines):
    candidates = sorted(FRAMES_DIR.glob("*.csv")) if FRAMES_DIR.exists() else []
    if not candidates:
        stats_lines.append("  [Frame Trace] SKIPPED — FPGA/FPGA_result/tracking_frames/ contains no CSV files.")
        return
    trace_path = candidates[0]
    df = pd.read_csv(trace_path)
    df.columns = [c.strip() for c in df.columns]
    x_col = df.columns[0]
    num_cols = [c for c in df.columns[1:] if pd.to_numeric(df[c], errors="coerce").notna().any()]
    if not num_cols:
        stats_lines.append(f"  [Frame Trace] SKIPPED — no numeric columns in {trace_path.name}.")
        return
    fig, ax = plt.subplots(figsize=(10.2, 4.5))
    for col in num_cols[:6]:
        ax.plot(df[x_col], pd.to_numeric(df[col], errors="coerce"), lw=1.4, label=col)
    ax.set_xlabel(x_col)
    ax.set_ylabel("Measured Value")
    ax.set_title(f"Phase 3 Real-Time Frame Trace — {trace_path.stem}")
    ax.legend(ncol=3, fontsize=7.8)
    fig.tight_layout()
    save_fig(fig, "fig_p3_kitti_seq0000_frame_trace.png", saved)
    stats_lines.append(f"  [Frame Trace] GENERATED from {trace_path.name}")


# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------
def main():
    saved = []
    stats_lines = ["=== SECTION 6.3 VERIFIED ZCU102 DATA SUMMARY ==="]

    bench_by_flt = {"lkf": [], "ekf": []}
    for bench_key, bench_lbl, flt, fname in WORKLOAD_TABLES:
        path = CSV_DIR / fname
        if not path.exists():
            stats_lines.append(f"  [MISSING] {path}")
            continue
        raw = pd.read_csv(path)
        df = clean_workload_df(raw)
        stats_lines.append(f"  [LOADED] {fname}: raw_rows={len(raw)}, numeric_workload_rows={len(df)}, range=[{fmt_n(df['_N'].min())}..{fmt_n(df['_N'].max())}]")
        plot_saddle(df, bench_key, bench_lbl, flt, saved, stats_lines)
        plot_time_stages(df, bench_key, bench_lbl, flt, saved)
        plot_time_adapt(df, bench_key, bench_lbl, flt, saved)
        bench_by_flt[flt].append((bench_lbl, df))

    for flt in ("lkf", "ekf"):
        if bench_by_flt[flt]:
            plot_speedup_envelope(bench_by_flt[flt], flt, saved, stats_lines)

    acc_by_flt = {"lkf": [], "ekf": []}
    for ds_lbl, flt, fname in ACCURACY_TABLES:
        path = CSV_DIR / fname
        if not path.exists():
            stats_lines.append(f"  [MISSING] {path}")
            continue
        df = pd.read_csv(path)
        df.columns = [c.strip() for c in df.columns]
        if "Dataset" not in df.columns:
            df["Dataset"] = ds_lbl
        acc_by_flt[flt].append(df)

    for flt in ("lkf", "ekf"):
        if acc_by_flt[flt]:
            plot_accuracy_stages(acc_by_flt[flt], flt, saved, stats_lines)

    s1_path = RAW_DIR / "stage1_pl_dataline_telemetry.csv"
    if s1_path.exists():
        plot_stage1_suite(pd.read_csv(s1_path), saved, stats_lines)
    else:
        stats_lines.append(f"  [MISSING] {s1_path}")

    s2_path = RAW_DIR / "stage2_permutations_telemetry.csv"
    if s2_path.exists():
        plot_stage2_suite(pd.read_csv(s2_path), saved)
    else:
        stats_lines.append(f"  [MISSING] {s2_path}")

    s3_path = RAW_DIR / "stage3_master_proof_telemetry.csv"
    if s3_path.exists():
        plot_stage3_suite(pd.read_csv(s3_path), saved, stats_lines)
    else:
        stats_lines.append(f"  [MISSING] {s3_path}")

    maybe_plot_frame_trace(saved, stats_lines)

    rep_files = list(REPORT_DIR.glob("*.rpt")) + list(REPORT_DIR.glob("*.csv"))
    if not rep_files:
        stats_lines.append("  [Vivado Reports] None found in FPGA/FPGA_result/reports/ — LUT/FF/BRAM/DSP utilization plots skipped (add Vivado .rpt/.csv to plot).")

    stats_lines.append(f"\n=== TOTAL PLOTS GENERATED: {len(saved)} ===")
    stats_lines.append(f"Output directory: {OUT_DIR}")

    report_path = REPORT_DIR / "section63_verified_stats.txt"
    report_path.write_text("\n".join(stats_lines) + "\n", encoding="utf-8")
    print("\n".join(stats_lines))
    print(f"\nSaved verified summary to: {report_path}")


if __name__ == "__main__":
    main()
