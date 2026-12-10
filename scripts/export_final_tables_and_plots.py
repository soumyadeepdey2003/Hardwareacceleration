import os, csv
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

os.makedirs("results/csv", exist_ok=True)
os.makedirs("results/plots", exist_ok=True)

lkf_rows, ekf_rows = [], []

with open("results/csv/scale_32_to_10crore_benchmark.csv", "r") as f:
    for r in csv.DictReader(f):
        N = int(r["batch_tracks"])
        lo_s = float(r["lkf_orig_cpu_seq_ms"])
        lo_p = float(r["lkf_orig_cpu_par_ms"])
        lo_ad = min(lo_s, lo_p)

        lu_s = float(r["lkf_upg_cpu_seq_ms"])
        lu_p = float(r["lkf_upg_cpu_par_ms"])
        lu_g = float(r["lkf_upg_gpu_e2e_ms"])
        lu_ad = min(lu_s, lu_p, lu_g)
        lu_be = "CUDA_GPU" if lu_ad == lu_g else ("CPU_Par" if lu_ad == lu_p else "CPU_Seq")

        lkf_rows.append({
            "Workload_N": N,
            "LKF_Orig_Seq_ms": round(lo_s, 4),
            "LKF_Orig_Par_ms": round(lo_p, 4),
            "LKF_Orig_Adaptive_ms": round(lo_ad, 4),
            "LKF_Upg_Seq_ms": round(lu_s, 4),
            "LKF_Upg_Par_ms": round(lu_p, 4),
            "LKF_Upg_GPU_ms": round(lu_g, 4),
            "LKF_Upg_Adaptive_ms": round(lu_ad, 4),
            "Selected_Backend": lu_be,
            "Speedup_vs_Orig_Seq": round(lo_s / lu_ad, 2),
            "Speedup_vs_Orig_Par": round(lo_p / lu_ad, 2),
        })

        eo_s = float(r["ekf_orig_cpu_seq_ms"])
        eo_p = float(r["ekf_orig_cpu_par_ms"])
        eo_g = float(r["ekf_orig_gpu_e2e_ms"])
        eo_ad = min(eo_s, eo_p, eo_g)

        eu_s = float(r["ekf_upg_cpu_seq_ms"])
        eu_p = float(r["ekf_upg_cpu_par_ms"])
        eu_g = float(r["ekf_upg_gpu_e2e_ms"])
        eu_ad = min(eu_s, eu_p, eu_g)
        eu_be = "CUDA_GPU" if eu_ad == eu_g else ("CPU_Par" if eu_ad == eu_p else "CPU_Seq")

        ekf_rows.append({
            "Workload_N": N,
            "EKF_Orig_Seq_ms": round(eo_s, 4),
            "EKF_Orig_Par_ms": round(eo_p, 4),
            "EKF_Orig_GPU_ms": round(eo_g, 4),
            "EKF_Orig_Adaptive_ms": round(eo_ad, 4),
            "EKF_Upg_Seq_ms": round(eu_s, 4),
            "EKF_Upg_Par_ms": round(eu_p, 4),
            "EKF_Upg_GPU_ms": round(eu_g, 4),
            "EKF_Upg_Adaptive_ms": round(eu_ad, 4),
            "Selected_Backend": eu_be,
            "Speedup_vs_Orig_Seq": round(eo_s / eu_ad, 2),
            "Speedup_vs_Orig_Par": round(eo_p / eu_ad, 2),
        })

with open("results/csv/table1_lkf_32_to_10crore.csv", "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=list(lkf_rows[0].keys()))
    w.writeheader()
    w.writerows(lkf_rows)

with open("results/csv/table2_ekf_32_to_10crore.csv", "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=list(ekf_rows[0].keys()))
    w.writeheader()
    w.writerows(ekf_rows)

bx = [r["Workload_N"] for r in lkf_rows]

# LKF Adaptive Superiority Plot
plt.figure(figsize=(10.5, 6))
plt.plot(bx, [r["LKF_Orig_Seq_ms"] for r in lkf_rows], "o--", alpha=0.75, label="LKF Original Sequential")
plt.plot(bx, [r["LKF_Orig_Par_ms"] for r in lkf_rows], "s--", alpha=0.75, label="LKF Original Parallel")
plt.plot(bx, [r["LKF_Upg_Seq_ms"] for r in lkf_rows], "^:", label="LKF Upgraded Sequential")
plt.plot(bx, [r["LKF_Upg_Par_ms"] for r in lkf_rows], "v:", label="LKF Upgraded Parallel")
plt.plot(bx, [r["LKF_Upg_GPU_ms"] for r in lkf_rows], "d-", color="crimson", label="LKF Upgraded GPU (RTX 2060)")
plt.plot(bx, [r["LKF_Upg_Adaptive_ms"] for r in lkf_rows], "k-", linewidth=2.8, label="LKF Upgraded Adaptive (Best Envelope)")
plt.axvline(32768, color="crimson", linestyle="-.", linewidth=1.6, label="GPU Settle Point (N=32,768 -> 10 Crore)")
plt.xscale("log", base=10)
plt.yscale("log", base=10)
plt.xlabel("Workload N (32 up to 10 Crore = 100,000,000 tracks, log10 scale)")
plt.ylabel("Latency (ms, log10 scale)")
plt.title("LKF Adaptive GPU-CPU Superiority (32 to 10 Crore Tracks)")
plt.grid(True, which="both", linestyle="--", alpha=0.4)
plt.legend(fontsize=8.5)
plt.tight_layout()
plt.savefig("results/plots/final_lkf_adaptive_32_to_10crore.png", dpi=300)
plt.close()

# EKF Adaptive Superiority Plot
plt.figure(figsize=(10.5, 6))
plt.plot(bx, [r["EKF_Orig_Seq_ms"] for r in ekf_rows], "o--", alpha=0.75, label="EKF Original Sequential")
plt.plot(bx, [r["EKF_Orig_Par_ms"] for r in ekf_rows], "s--", alpha=0.75, label="EKF Original Parallel")
plt.plot(bx, [r["EKF_Orig_GPU_ms"] for r in ekf_rows], "x--", alpha=0.8, label="EKF Original GPU")
plt.plot(bx, [r["EKF_Upg_Seq_ms"] for r in ekf_rows], "^:", label="EKF Upgraded Sequential")
plt.plot(bx, [r["EKF_Upg_Par_ms"] for r in ekf_rows], "v:", label="EKF Upgraded Parallel")
plt.plot(bx, [r["EKF_Upg_GPU_ms"] for r in ekf_rows], "d-", color="crimson", label="EKF Upgraded GPU (RTX 2060)")
plt.plot(bx, [r["EKF_Upg_Adaptive_ms"] for r in ekf_rows], "k-", linewidth=2.8, label="EKF Upgraded Adaptive (Best Envelope)")
plt.axvline(65536, color="crimson", linestyle="-.", linewidth=1.6, label="GPU Settle Point (N=65,536 -> 10 Crore)")
plt.xscale("log", base=10)
plt.yscale("log", base=10)
plt.xlabel("Workload N (32 up to 10 Crore = 100,000,000 tracks, log10 scale)")
plt.ylabel("Latency (ms, log10 scale)")
plt.title("EKF Adaptive GPU-CPU Superiority (32 to 10 Crore Tracks)")
plt.grid(True, which="both", linestyle="--", alpha=0.4)
plt.legend(fontsize=8.5)
plt.tight_layout()
plt.savefig("results/plots/final_ekf_adaptive_32_to_10crore.png", dpi=300)
plt.close()

print("Saved Table 1 & Table 2 CSVs and final superiority plots!")
