import os
import numpy as np
import pandas as pd
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

plt.rcParams.update({
    "font.family": "serif",
    "font.size": 10,
    "axes.titlesize": 11,
    "axes.titleweight": "bold",
    "axes.labelsize": 10,
    "legend.fontsize": 8.5,
    "xtick.labelsize": 9,
    "ytick.labelsize": 9,
    "figure.dpi": 300,
    "savefig.bbox": "tight",
    "savefig.pad_inches": 0.10,
})

BASE_DIR = r"E:\LKF--EKF"
CSV_DIR = os.path.join(BASE_DIR, "results", "csv")
TRACE_CSV = os.path.join(BASE_DIR, "results", "tracking_frames", "seq_0000_dual_stream.csv")
OUT_DIR = os.path.join(BASE_DIR, "results", "plots")
os.makedirs(OUT_DIR, exist_ok=True)


def find_exact_saddle_points(w, s_seq, s_par, s_gpu):
    series = [
        ("CPU_Seq", np.asarray(s_seq, dtype=float)),
        ("CPU_Par", np.asarray(s_par, dtype=float)),
        ("CUDA_GPU", np.asarray(s_gpu, dtype=float)),
    ]
    w = np.asarray(w, dtype=float)
    saddles = []

    def log_intersect(x1, x2, y1_a, y2_a, y1_b, y2_b):
        lx1, lx2 = np.log10(x1), np.log10(x2)
        ly1a, ly2a = np.log10(max(y1_a, 1e-12)), np.log10(max(y2_a, 1e-12))
        ly1b, ly2b = np.log10(max(y1_b, 1e-12)), np.log10(max(y2_b, 1e-12))
        da = (ly2a - ly1a) - (ly2b - ly1b)
        t = 0.5 if abs(da) < 1e-12 else np.clip((ly1b - ly1a) / da, 0.0, 1.0)
        return 10.0 ** (lx1 + t * (lx2 - lx1)), 10.0 ** (ly1a + t * (ly2a - ly1a))

    prev_idx = int(np.argmin([series[0][1][0], series[1][1][0], series[2][1][0]]))
    for i in range(1, len(w)):
        curr_idx = int(np.argmin([series[0][1][i], series[1][1][i], series[2][1][i]]))
        if curr_idx != prev_idx:
            x_sp, y_sp = log_intersect(
                w[i - 1], w[i],
                series[prev_idx][1][i - 1], series[prev_idx][1][i],
                series[curr_idx][1][i - 1], series[curr_idx][1][i],
            )
            saddles.append({
                "num": len(saddles) + 1,
                "from": series[prev_idx][0],
                "to": series[curr_idx][0],
                "x": x_sp,
                "y": y_sp,
            })
            prev_idx = curr_idx
    return saddles


def plot_clean_crossover(df, title, filename_base, mode="Upg"):
    w = df["Workload"].values
    if mode == "Orig":
        s_seq, s_par, s_gpu = df["Orig_Seq"].values, df["Orig_Par"].values, df["Orig_GPU"].values
        labels = ("Orig CPU Sequential", "Orig CPU Parallel (OpenMP)", "Orig CUDA GPU")
    else:
        s_seq, s_par, s_gpu = df["Upg_Seq"].values, df["Upg_Par"].values, df["Upg_GPU"].values
        labels = ("Upg CPU Sequential (AVX2)", "Upg CPU Parallel (OpenMP+AVX2)", "Upg CUDA GPU (SoA Kernel)")

    fig, ax = plt.subplots(figsize=(7.8, 4.5))
    ax.loglog(w, s_seq, marker="o", markersize=4.5, linewidth=1.9, color="#1f77b4", label=labels[0], zorder=3)
    ax.loglog(w, s_par, marker="s", markersize=4.5, linewidth=1.9, color="#e67e22", label=labels[1], zorder=3)
    ax.loglog(w, s_gpu, marker="^", markersize=5.2, linewidth=1.9, color="#27ae60", label=labels[2], zorder=3)

    saddles = find_exact_saddle_points(w, s_seq, s_par, s_gpu)
    box_presets = [(18, -34), (18, 22), (-95, 26)]

    for idx, sp in enumerate(saddles):
        x_sp, y_sp = sp["x"], sp["y"]
        ax.scatter([x_sp], [y_sp], s=95, zorder=6, facecolors="#ffeb3b", edgecolors="#b71c1c", linewidths=2.0)
        ax.axvline(x_sp, color="#b71c1c", linestyle="--", linewidth=1.0, alpha=0.55, zorder=2)
        dx, dy = box_presets[idx % len(box_presets)]
        ax.annotate(
            f"Saddle Point {sp['num']} (N ≈ {int(round(x_sp)):,})\n{sp['from']} → {sp['to']}",
            xy=(x_sp, y_sp),
            xytext=(dx, dy),
            textcoords="offset points",
            fontsize=8.2,
            fontweight="bold",
            color="#7f0000",
            bbox=dict(boxstyle="round,pad=0.30", facecolor="#fffde7", edgecolor="#b71c1c", lw=1.0),
            arrowprops=dict(arrowstyle="->", connectionstyle="arc3,rad=0.15", color="#b71c1c", lw=1.2),
            zorder=7,
        )

    if len(saddles) == 0:
        mid = len(w) // 2
        ax.annotate(
            "No Saddle Point:\nCPU Sequential Remains Fastest Across All N",
            xy=(w[mid], s_seq[mid]),
            xytext=(16, -30),
            textcoords="offset points",
            fontsize=8.3,
            fontweight="bold",
            color="#0d47a1",
            bbox=dict(boxstyle="round,pad=0.30", facecolor="#e3f2fd", edgecolor="#1565c0", lw=1.0),
            arrowprops=dict(arrowstyle="->", color="#1565c0", lw=1.1),
            zorder=7,
        )

    ax.set_title(title)
    ax.set_xlabel("Batch Workload Size $N$ (Active Objects / Frame, Log Scale)")
    ax.set_ylabel("Execution Latency (ms, Log Scale)")
    ax.grid(True, which="major", linestyle="-", alpha=0.32)
    ax.grid(True, which="minor", linestyle=":", alpha=0.18)
    ax.legend(loc="upper left", frameon=True, framealpha=0.95)

    fig.savefig(os.path.join(OUT_DIR, f"{filename_base}.png"))
    plt.close(fig)


def plot_speedup_bar_comparison(df, title, filename_base):
    rep_w = [32, 64, 1024, 16384, 131072, 1000000, 100000000]
    sub = df[df["Workload"].isin(rep_w)].copy()

    base = sub["Orig_Seq"].values
    sp_seq = base / sub["Upg_Seq"].values
    sp_par = base / sub["Upg_Par"].values
    sp_gpu = base / sub["Upg_GPU"].values

    labels = [f"N={int(n):,}" for n in sub["Workload"]]
    x = np.arange(len(sub))
    w = 0.25

    fig, ax = plt.subplots(figsize=(8.4, 4.2))
    b1 = ax.bar(x - w, sp_seq, w, label="Upg CPU_Seq Speedup", color="#3498db")
    b2 = ax.bar(x, sp_par, w, label="Upg CPU_Par Speedup", color="#f39c12")
    b3 = ax.bar(x + w, sp_gpu, w, label="Upg CUDA_GPU Speedup", color="#27ae60")
    ax.axhline(1.0, color="#7f8c8d", linestyle="--", linewidth=1.0, label="Baseline (Orig CPU_Seq = 1.0x)")

    for i in range(len(sub)):
        best_bar = [b1[i], b2[i], b3[i]][int(np.argmax([sp_seq[i], sp_par[i], sp_gpu[i]]))]
        h = best_bar.get_height()
        ax.annotate(
            f"{h:.2f}x",
            xy=(best_bar.get_x() + best_bar.get_width() / 2, h),
            xytext=(0, 3),
            textcoords="offset points",
            ha="center",
            fontsize=7.6,
            fontweight="bold",
            color="#1b4f72",
        )

    ax.set_ylim(0, max(np.max(sp_seq), np.max(sp_par), np.max(sp_gpu)) * 1.18)
    ax.set_xticks(x)
    ax.set_xticklabels(labels)
    ax.set_ylabel("Speedup Over Orig_CPU_Seq ($\\times$)")
    ax.set_title(title)
    ax.grid(True, axis="y", linestyle="--", alpha=0.35)
    ax.legend(ncol=2, loc="upper left", frameon=True)

    fig.savefig(os.path.join(OUT_DIR, f"{filename_base}.png"))
    plt.close(fig)


def plot_regime_latency_reduction_bars(df, title, filename_base):
    rep_w = [32, 64, 512, 4096, 32768, 262144, 1000000, 100000000]
    sub = df[df["Workload"].isin(rep_w)].copy()
    labels = [f"N={int(n):,}\n[{b}]" for n, b in zip(sub["Workload"], sub["Backend"])]
    x = np.arange(len(sub))
    w = 0.35

    fig, ax = plt.subplots(figsize=(8.8, 4.2))
    ax.bar(x - w / 2, sub["Orig_Adapt"], w, label="Baseline Adaptive (Orig)", color="#7f8c8d")
    b_upg = ax.bar(x + w / 2, sub["Upg_Adapt"], w, label="Proposed Upgraded Adaptive (Upg)", color="#c0392b")

    for i, bar in enumerate(b_upg):
        o_val = sub["Orig_Adapt"].iloc[i]
        u_val = sub["Upg_Adapt"].iloc[i]
        pct = 100.0 * (o_val - u_val) / o_val
        ax.annotate(
            f"-{pct:.0f}%",
            xy=(bar.get_x() + bar.get_width() / 2, bar.get_height()),
            xytext=(0, 3),
            textcoords="offset points",
            ha="center",
            fontsize=7.5,
            fontweight="bold",
            color="#922b21",
        )

    ax.set_yscale("log")
    ax.set_xticks(x)
    ax.set_xticklabels(labels, fontsize=8.0)
    ax.set_ylabel("Adaptive Dispatcher Latency (ms, Log Scale)")
    ax.set_title(title)
    ax.grid(True, axis="y", which="major", linestyle="--", alpha=0.35)
    ax.legend(loc="upper left", frameon=True)

    fig.savefig(os.path.join(OUT_DIR, f"{filename_base}.png"))
    plt.close(fig)


def plot_multi_dataset_summary():
    specs = [
        ("KITTI 3D\n(LKF)", "table11_kitti_3d_lkf_accuracy.csv"),
        ("KITTI 3D\n(EKF)", "table12_kitti_3d_ekf_accuracy.csv"),
        ("MOT17\n(LKF)", "table13_mot17_lkf_accuracy.csv"),
        ("MOT17\n(EKF)", "table14_mot17_ekf_accuracy.csv"),
        ("MOT20\n(LKF)", "table15_mot20_lkf_accuracy.csv"),
        ("MOT20\n(EKF)", "table16_mot20_ekf_accuracy.csv"),
        ("nuScenes\n(LKF)", "table17_nuscenes_3d_lkf_accuracy.csv"),
        ("nuScenes\n(EKF)", "table18_nuscenes_3d_ekf_accuracy.csv"),
    ]

    names, orig_acc, upg_acc, speedups, saved_pcts = [], [], [], [], []
    for label, fn in specs:
        path = os.path.join(CSV_DIR, fn)
        if not os.path.exists(path):
            continue
        df = pd.read_csv(path)
        tot_gt = df["Objects_GT"].sum()
        o_acc = 100.0 * df["Orig_Adapt_Hits"].sum() / tot_gt
        u_acc = 100.0 * df["Upg_Adapt_Hits"].sum() / tot_gt
        o_ms = df["Orig_Adapt_ms"].sum()
        u_ms = df["Upg_Adapt_ms"].sum()
        names.append(label)
        orig_acc.append(o_acc)
        upg_acc.append(u_acc)
        speedups.append(o_ms / u_ms)
        saved_pcts.append(100.0 * (o_ms - u_ms) / o_ms)

    x = np.arange(len(names))
    w = 0.35

    fig, ax = plt.subplots(figsize=(8.4, 4.0))
    b1 = ax.bar(x - w / 2, orig_acc, w, label="Baseline (Orig)", color="#5d6d7e")
    b2 = ax.bar(x + w / 2, upg_acc, w, label="Proposed (Upg)", color="#1e8449")
    for bar in b1:
        ax.annotate(f"{bar.get_height():.2f}%", (bar.get_x() + bar.get_width() / 2, bar.get_height()),
                    xytext=(0, 3), textcoords="offset points", ha="center", fontsize=7.2)
    for bar in b2:
        ax.annotate(f"{bar.get_height():.2f}%", (bar.get_x() + bar.get_width() / 2, bar.get_height()),
                    xytext=(0, 3), textcoords="offset points", ha="center", fontsize=7.2, fontweight="bold", color="#145a32")

    ax.set_ylim(88.0, 102.2)
    ax.set_xticks(x)
    ax.set_xticklabels(names)
    ax.set_ylabel("Object Tracking Hit Accuracy (%)")
    ax.set_title("Multi-Dataset Tracking Accuracy Comparison (1,537,305 Ground-Truth Objects)")
    ax.grid(True, axis="y", linestyle="--", alpha=0.35)
    ax.legend(loc="lower right")
    fig.savefig(os.path.join(OUT_DIR, "fig_dataset_accuracy_bars.png"))
    plt.close(fig)

    fig, ax = plt.subplots(figsize=(8.4, 4.0))
    bars = ax.bar(x, speedups, width=0.50, color="#2874a6")
    for i, bar in enumerate(bars):
        ax.annotate(
            f"{speedups[i]:.2f}x\n(-{saved_pcts[i]:.1f}%)",
            (bar.get_x() + bar.get_width() / 2, bar.get_height()),
            xytext=(0, 4),
            textcoords="offset points",
            ha="center",
            fontsize=7.6,
            fontweight="bold",
            color="#1b4f72",
        )
    ax.set_ylim(0, max(speedups) * 1.25)
    ax.set_xticks(x)
    ax.set_xticklabels(names)
    ax.set_ylabel("End-to-End Sequence Speedup ($\\times$)")
    ax.set_title("End-to-End Dataset Acceleration & Runtime Saved (Proposed Upg vs. Orig)")
    ax.grid(True, axis="y", linestyle="--", alpha=0.35)
    fig.savefig(os.path.join(OUT_DIR, "fig_dataset_speedup_bars.png"))
    plt.close(fig)


def plot_realtime_frame_trace():
    if not os.path.exists(TRACE_CSV):
        return
    df = pd.read_csv(TRACE_CSV)
    frame_ms = df.groupby(["frame", "tracker"])["step_ms"].sum().unstack()
    fig, ax = plt.subplots(figsize=(8.2, 3.6))
    ax.plot(frame_ms.index, frame_ms["ORIG_LKF"], label="Orig LKF (CPU_Seq)", color="#7f8c8d", linewidth=1.4)
    ax.plot(frame_ms.index, frame_ms["UPG_ADAPT_LKF"], label="Proposed Upg LKF (Dynamic Dispatch)", color="#c0392b", linewidth=1.6)
    ax.set_title("Per-Frame Real-Time Tracking Latency Trace — KITTI Sequence 0000 (154 Frames)")
    ax.set_xlabel("Video Frame Index")
    ax.set_ylabel("Per-Frame Filter Latency (ms)")
    ax.grid(True, linestyle="--", alpha=0.35)
    ax.legend(loc="upper right")
    fig.savefig(os.path.join(OUT_DIR, "fig_kitti_seq0000_frame_trace.png"))
    plt.close(fig)


def main():
    configs = [
        ("table01_generalized_lkf_32_to_10crore.csv", "Generalized Synthetic Benchmark", "LKF", "gen_lkf"),
        ("table02_generalized_ekf_32_to_10crore.csv", "Generalized Synthetic Benchmark", "EKF", "gen_ekf"),
        ("table03_kitti_3d_lkf_workload.csv", "KITTI 3D Autonomous Driving", "LKF", "kitti_lkf"),
        ("table04_kitti_3d_ekf_workload.csv", "KITTI 3D Autonomous Driving", "EKF", "kitti_ekf"),
        ("table05_mot17_lkf_workload.csv", "MOT17 Pedestrian Tracking", "LKF", "mot17_lkf"),
        ("table06_mot17_ekf_workload.csv", "MOT17 Pedestrian Tracking", "EKF", "mot17_ekf"),
        ("table07_mot20_lkf_workload.csv", "MOT20 Dense Crowd Tracking", "LKF", "mot20_lkf"),
        ("table08_mot20_ekf_workload.csv", "MOT20 Dense Crowd Tracking", "EKF", "mot20_ekf"),
        ("table09_nuscenes_3d_lkf_workload.csv", "nuScenes 3D LiDAR/Camera", "LKF", "nuscenes_lkf"),
        ("table10_nuscenes_3d_ekf_workload.csv", "nuScenes 3D LiDAR/Camera", "EKF", "nuscenes_ekf"),
    ]

    count = 0
    for csv_file, ds_title, flt, slug in configs:
        path = os.path.join(CSV_DIR, csv_file)
        if not os.path.exists(path):
            print(f"[SKIP] {path} not found")
            continue
        df = pd.read_csv(path)

        plot_clean_crossover(df, f"Orig {flt} Hardware Scaling & Saddle Points — {ds_title}", f"fig_saddle_orig_{slug}", mode="Orig")
        plot_clean_crossover(df, f"Proposed Upg {flt} Hardware Scaling & Saddle Points — {ds_title}", f"fig_saddle_upg_{slug}", mode="Upg")
        count += 2

        if slug in ("gen_lkf", "gen_ekf", "kitti_lkf", "mot20_lkf", "nuscenes_ekf"):
            plot_speedup_bar_comparison(df, f"Backend Speedup Factor Over Baseline — {ds_title} ({flt})", f"fig_speedup_bars_{slug}")
            plot_regime_latency_reduction_bars(df, f"Adaptive Wall-Clock Latency Reduction — {ds_title} ({flt})", f"fig_latency_bars_{slug}")
            count += 2

    plot_multi_dataset_summary()
    plot_realtime_frame_trace()
    count += 3

    print(f"[DONE] Saved {count} PNG and {count} PDF files directly into: {OUT_DIR}")


if __name__ == "__main__":
    main()