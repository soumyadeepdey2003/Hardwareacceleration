import csv
import os
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

os.makedirs("results/plots", exist_ok=True)

def format_indian_label(n: int) -> str:
    if n == 1_000_000:
        return "10 Lakh (1M)"
    if n == 5_000_000:
        return "50 Lakh (5M)"
    if n == 10_000_000:
        return "1 Crore (10M)"
    if n == 25_000_000:
        return "2.5 Crore (25M)"
    if n == 50_000_000:
        return "5 Crore (50M)"
    if n == 100_000_000:
        return "10 Crore (100M)"
    return f"{n:,}"

def update_csv_labels(path: str):
    with open(path, "r", newline="") as f:
        reader = csv.DictReader(f)
        old_fields = list(reader.fieldnames)
        rows = list(reader)

    if "Workload_Label" not in old_fields:
        new_fields = [old_fields[0], "Workload_Label"] + old_fields[1:]
    else:
        new_fields = old_fields

    for r in rows:
        n = int(r["Benchmark_Workload"])
        r["Workload_Label"] = format_indian_label(n)

    with open(path, "w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=new_fields)
        writer.writeheader()
        writer.writerows(rows)
    return rows

lkf = update_csv_labels("results/csv/table1_lkf_32_to_10crore.csv")
ekf = update_csv_labels("results/csv/table2_ekf_32_to_10crore.csv")

def plot_cpu_gpu_crossover(rows, title, out_path, prefix):
    N = [int(r["Benchmark_Workload"]) for r in rows]
    cpu_seq = [float(r[f"{prefix}_Upgraded_Sequential_ms"]) for r in rows]
    cpu_par = [float(r[f"{prefix}_Upgraded_Parallel_ms"]) for r in rows]
    cpu_best = [min(s, p) for s, p in zip(cpu_seq, cpu_par)]
    gpu = [float(r[f"{prefix}_Upgraded_GPU_ms"]) for r in rows]
    adap = [float(r[f"{prefix}_Upgraded_Adaptive_ms"]) for r in rows]

    settle_idx = next((i for i in range(len(N)) if all(gpu[j] < cpu_best[j] for j in range(i, len(N)))), None)

    plt.figure(figsize=(10.5, 6.0))
    plt.plot(N, cpu_best, "s--", color="#1f77b4", linewidth=2.2, markersize=6,
             label="Upgraded CPU Best (Sequential / OpenMP 12 Threads)")
    plt.plot(N, gpu, "d-", color="#d62728", linewidth=2.2, markersize=6,
             label="Upgraded CUDA GPU (NVIDIA RTX 2060)")
    plt.plot(N, adap, "k-", linewidth=2.8, alpha=0.85,
             label="Upgraded Adaptive Dispatcher (Active Path)")

    if settle_idx is not None:
        sx, sy = N[settle_idx], gpu[settle_idx]
        plt.axvline(sx, color="#2ca02c", linestyle="-.", linewidth=1.8,
                    label=f"GPU Crossover / Settle Point (N = {sx:,})")
        plt.scatter([sx], [sy], color="#2ca02c", s=130, zorder=6, edgecolor="black")
        plt.annotate(
            f"Crossover / Settle Point\nN = {sx:,} tracks\n(GPU = {sy:.2f} ms < CPU = {cpu_best[settle_idx]:.2f} ms)",
            xy=(sx, sy), xytext=(sx * 0.05, sy * 3.8),
            arrowprops=dict(arrowstyle="->", color="#2ca02c", lw=1.6),
            fontsize=9.5, fontweight="bold",
            bbox=dict(boxstyle="round,pad=0.35", fc="#f0fff0", ec="#2ca02c", lw=1.2)
        )
        plt.axvspan(N[0], N[settle_idx], color="#1f77b4", alpha=0.06, label="CPU-Optimal Regime")
        plt.axvspan(N[settle_idx], N[-1], color="#d62728", alpha=0.06, label="GPU-Optimal Regime (up to 10 Crore)")

    plt.xscale("log", base=10)
    plt.yscale("log", base=10)
    plt.xlabel("Workload Size N (Tracks: 32 up to 10 Crore = 100,000,000, log10 scale)", fontsize=10.5)
    plt.ylabel("Execution Time per Step (ms, log10 scale)", fontsize=10.5)
    plt.title(title, fontsize=12, fontweight="bold")
    plt.grid(True, which="both", linestyle="--", alpha=0.35)
    plt.legend(fontsize=8.8, loc="upper left")
    plt.tight_layout()
    plt.savefig(out_path, dpi=300)
    plt.close()

def plot_all_variants(rows, title, out_path, prefix):
    N = [int(r["Benchmark_Workload"]) for r in rows]
    plt.figure(figsize=(11, 6.2))
    plt.plot(N, [float(r[f"{prefix}_Original_Sequential_ms"]) for r in rows], "o--", alpha=0.75, label=f"{prefix} Original Sequential")
    plt.plot(N, [float(r[f"{prefix}_Original_Parallel_ms"]) for r in rows], "s--", alpha=0.75, label=f"{prefix} Original Parallel")
    plt.plot(N, [float(r[f"{prefix}_Original_GPU_ms"]) for r in rows], "x--", alpha=0.75, label=f"{prefix} Original GPU")
    plt.plot(N, [float(r[f"{prefix}_Original_Adaptive_ms"]) for r in rows], "^:", alpha=0.8, label=f"{prefix} Original Adaptive")
    plt.plot(N, [float(r[f"{prefix}_Upgraded_Sequential_ms"]) for r in rows], "v:", label=f"{prefix} Upgraded Sequential")
    plt.plot(N, [float(r[f"{prefix}_Upgraded_Parallel_ms"]) for r in rows], "<:", label=f"{prefix} Upgraded Parallel")
    plt.plot(N, [float(r[f"{prefix}_Upgraded_GPU_ms"]) for r in rows], "d-", color="#d62728", label=f"{prefix} Upgraded GPU")
    plt.plot(N, [float(r[f"{prefix}_Upgraded_Adaptive_ms"]) for r in rows], "k-", linewidth=2.6, label=f"{prefix} Upgraded Adaptive (Ours)")

    plt.xscale("log", base=10)
    plt.yscale("log", base=10)
    plt.xlabel("Workload Size N (32 up to 10 Crore = 100,000,000, log10 scale)", fontsize=10.5)
    plt.ylabel("Execution Time (ms, log10 scale)", fontsize=10.5)
    plt.title(title, fontsize=12, fontweight="bold")
    plt.grid(True, which="both", linestyle="--", alpha=0.35)
    plt.legend(fontsize=8.5, ncol=2, loc="upper left")
    plt.tight_layout()
    plt.savefig(out_path, dpi=300)
    plt.close()

def plot_speedup_bars(rows, title, out_path):
    labels = [r["Workload_Label"] for r in rows]
    gain_seq = [float(r["Speedup_vs_Orig_Seq_x"]) for r in rows]
    gain_adp = [float(r["Speedup_vs_Orig_Adaptive_x"]) for r in rows]
    x = list(range(len(labels)))
    w = 0.38

    plt.figure(figsize=(12.5, 5.8))
    plt.bar([i - w/2 for i in x], gain_seq, w, color="#1f77b4", label="Speedup vs. Original Sequential (x Times Faster)")
    plt.bar([i + w/2 for i in x], gain_adp, w, color="#2ca02c", label="Speedup vs. Original Adaptive (x Times Faster)")
    plt.axhline(1.0, color="crimson", linestyle="--", linewidth=1.2, label="1.0x Baseline Parity")
    plt.xticks(x, labels, rotation=45, ha="right", fontsize=8.5)
    plt.ylabel("Speedup Factor (x Times Faster)", fontsize=10.5)
    plt.xlabel("Workload Size N (Hundred, Thousand, Lakh, Crore)", fontsize=10.5)
    plt.title(title, fontsize=12, fontweight="bold")
    plt.grid(axis="y", linestyle="--", alpha=0.35)
    plt.legend(fontsize=9)
    plt.tight_layout()
    plt.savefig(out_path, dpi=300)
    plt.close()

plot_cpu_gpu_crossover(lkf, "LKF: CPU vs. GPU Crossover & Settle-Point Analysis (32 to 10 Crore Tracks)",
                       "results/plots/fig1_lkf_cpu_gpu_crossover_settle_point.png", "LKF")
plot_cpu_gpu_crossover(ekf, "EKF: CPU vs. GPU Crossover & Settle-Point Analysis (32 to 10 Crore Tracks)",
                       "results/plots/fig2_ekf_cpu_gpu_crossover_settle_point.png", "EKF")
plot_all_variants(lkf, "LKF All 8 Variants Scaling Comparison (32 to 10 Crore Tracks)",
                  "results/plots/fig3_lkf_all_variants_scaling.png", "LKF")
plot_all_variants(ekf, "EKF All 8 Variants Scaling Comparison (32 to 10 Crore Tracks)",
                  "results/plots/fig4_ekf_all_variants_scaling.png", "EKF")
plot_speedup_bars(lkf, "LKF Upgraded Adaptive Speedup Factor (32 to 10 Crore Tracks)",
                  "results/plots/fig5_lkf_speedup_factor.png")
plot_speedup_bars(ekf, "EKF Upgraded Adaptive Speedup Factor (32 to 10 Crore Tracks)",
                  "results/plots/fig6_ekf_speedup_factor.png")
print("Updated CSV labels (Hundred, Thousand, Lakh, Crore) and regenerated all 6 figures in results/plots/!")
