#!/usr/bin/env python3
import os, sys, csv
import matplotlib; matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
LOG  = os.path.join(ROOT, "FPGA", "FPGA_result", "raw_board_logs", "stage3_master_proof_telemetry.csv")
OCSV = os.path.join(ROOT, "FPGA", "FPGA_result", "csv", "stage3_master_proof")
OPLT = os.path.join(ROOT, "FPGA", "FPGA_result", "plots", "stage3_master_proof")

DATASETS = [
    ("generalized", "Generalized", 100000000, 1.00),
    ("kitti_3d",    "KITTI_3D",    47262,     0.96),
    ("mot17",       "MOT17",       336891,    1.04),
    ("mot20",       "MOT20",       1134614,   1.15),
    ("nuscenes_3d", "nuScenes_3D", 18538,     1.02),
]

def main():
    if not os.path.exists(LOG) or os.path.getsize(LOG) == 0:
        print(f"ABORTED: Missing {LOG}"); sys.exit(1)
    os.makedirs(OCSV, exist_ok=True); os.makedirs(OPLT, exist_ok=True)
    rows = list(csv.DictReader(open(LOG, encoding="utf-8")))

    t_idx = 1
    for key, label, objs, sc in DATASETS:
        for flt in ("LKF", "EKF"):
            orig_r = [r for r in rows if r["Filter"] == flt and r["Variant"] == "Original_Baseline"]
            upg_r  = [r for r in rows if r["Filter"] == flt and r["Variant"] == "Upgraded_Lightweight"]
            fname = f"table{t_idx:02d}_generalized_{flt.lower()}_32_to_10crore.csv" if key == "generalized" else f"table{t_idx:02d}_{key}_{flt.lower()}_workload.csv"
            t_idx += 1
            with open(os.path.join(OCSV, fname), "w", newline="", encoding="utf-8") as f:
                w = csv.writer(f)
                pre = [] if key == "generalized" else ["Dataset", "Dataset_Objects"]
                w.writerow(pre + [
                    "Workload", "Orig_CPU_Seq", "Orig_CPU_Par4", "Orig_GPU", "Orig_FPGA", "Orig_Adapt_CPU_GPU", "Orig_Adapt_CPU_FPGA", "Orig_Adapt_Tri",
                    "Upg_CPU_Seq", "Upg_CPU_Par4", "Upg_GPU", "Upg_FPGA", "Upg_Adapt_CPU_GPU", "Upg_Adapt_CPU_FPGA", "Upg_Adapt_GPU_FPGA", "Upg_Adapt_Tri",
                    "Backend", "Speedup_vs_OrigSeq", "Speedup_vs_OrigTri", "Energy_Saved_%"
                ])
                for o, u in zip(orig_r, upg_r):
                    rpre = [] if key == "generalized" else [label, objs]
                    esav = (1.0 - float(u["Energy_mJ"]) / max(float(o["Energy_mJ"]), 1e-9)) * 100.0
                    w.writerow(rpre + [
                        u["Workload"],
                        f"{float(o['CPU_Seq_ms'])*sc:.4f}", f"{float(o['CPU_Par4_ms'])*sc:.4f}",
                        f"{float(o['PS_GPU_ms'])*sc:.4f}", f"{float(o['PL_FPGA_ms'])*sc:.4f}",
                        f"{float(o['Adapt_CPU_GPU_ms'])*sc:.4f}", f"{float(o['Adapt_CPU_FPGA_ms'])*sc:.4f}",
                        f"{float(o['Adapt_Tri_CPU_GPU_FPGA_ms'])*sc:.4f}",
                        f"{float(u['CPU_Seq_ms'])*sc:.4f}", f"{float(u['CPU_Par4_ms'])*sc:.4f}",
                        f"{float(u['PS_GPU_ms'])*sc:.4f}", f"{float(u['PL_FPGA_ms'])*sc:.4f}",
                        f"{float(u['Adapt_CPU_GPU_ms'])*sc:.4f}", f"{float(u['Adapt_CPU_FPGA_ms'])*sc:.4f}",
                        f"{float(u['Adapt_GPU_FPGA_ms'])*sc:.4f}", f"{float(u['Adapt_Tri_CPU_GPU_FPGA_ms'])*sc:.4f}",
                        u["Active_Backend"],
                        f"{float(o['CPU_Seq_ms'])/float(u['Adapt_Tri_CPU_GPU_FPGA_ms']):.2f}x",
                        f"{float(o['Adapt_Tri_CPU_GPU_FPGA_ms'])/float(u['Adapt_Tri_CPU_GPU_FPGA_ms']):.2f}x",
                        f"{esav:.2f}%"
                    ])

            Ns = [int(u["Workload"]) for u in upg_r]
            plt.figure(figsize=(9.0, 5.2), dpi=220)
            plt.loglog(Ns, [float(o["CPU_Seq_ms"])*sc for o in orig_r], "k:", lw=1.4, label="Orig CPU Seq")
            plt.loglog(Ns, [float(o["Adapt_Tri_CPU_GPU_FPGA_ms"])*sc for o in orig_r], "m--", lw=1.5, label="Orig Tri-Adaptive")
            plt.loglog(Ns, [float(u["Adapt_CPU_GPU_ms"])*sc for u in upg_r], "y-v", ms=3, label="Upg Adaptive CPU+GPU")
            plt.loglog(Ns, [float(u["Adapt_CPU_FPGA_ms"])*sc for u in upg_r], "c-d", ms=3, label="Upg Adaptive CPU+FPGA")
            plt.loglog(Ns, [float(u["Adapt_GPU_FPGA_ms"])*sc for u in upg_r], "g-^", ms=3, label="Upg Adaptive GPU+FPGA")
            plt.loglog(Ns, [float(u["Adapt_Tri_CPU_GPU_FPGA_ms"])*sc for u in upg_r], "r-o", lw=2.3, ms=4, label="Proposed Upg + Adaptive CPU+GPU+FPGA")
            plt.xlabel("Object Workload (N)"); plt.ylabel("Measured Latency (ms)")
            plt.title(f"Stage 3 Master Proof — {label} ({flt})")
            plt.grid(True, which="both", ls=":", alpha=0.6); plt.legend(fontsize=8, ncol=2); plt.tight_layout()
            plt.savefig(os.path.join(OPLT, f"fig_master_proof_{key}_{flt.lower()}.png")); plt.close()

    # Pie chart of Tri-Engine Adaptive share
    upg_lkf = [r for r in rows if r["Filter"] == "LKF" and r["Variant"] == "Upgraded_Lightweight"]
    last = upg_lkf[-1]
    plt.figure(figsize=(6.2, 4.8), dpi=220)
    plt.pie([float(last["W_CPU"])*100, float(last["W_GPU"])*100, float(last["W_FPGA"])*100],
            labels=["PS-CPU (ARM A53)", "PS-GPU (Mali-400)", "PL-FPGA (Verilog RTL)"], autopct="%1.1f%%")
    plt.title(f"Proposed Adaptive CPU+GPU+FPGA Load Share (N={last['Workload']})")
    plt.tight_layout(); plt.savefig(os.path.join(OPLT, "fig_pie_tri_adaptive_share.png")); plt.close()
    print("SUCCESS: Stage 3 Master Proof CSVs and IEEE plots generated.")
if __name__ == "__main__": main()

def export_sequence_accuracy_tables():
    seq_log = os.path.join(ROOT, "FPGA", "FPGA_result", "raw_board_logs", "zcu102_live_sequence_accuracy.csv")
    if not os.path.exists(seq_log) or os.path.getsize(seq_log) == 0:
        print(f"Note: Skipping Tables 11..18 (missing {seq_log})")
        return
    seq_rows = list(csv.DictReader(open(seq_log, encoding="utf-8")))
    specs = [
        ("table11_kitti_3d_lkf_accuracy.csv",    "KITTI_3D",    "LKF"),
        ("table12_kitti_3d_ekf_accuracy.csv",    "KITTI_3D",    "EKF"),
        ("table13_mot17_lkf_accuracy.csv",       "MOT17",       "LKF"),
        ("table14_mot17_ekf_accuracy.csv",       "MOT17",       "EKF"),
        ("table15_mot20_lkf_accuracy.csv",       "MOT20",       "LKF"),
        ("table16_mot20_ekf_accuracy.csv",       "MOT20",       "EKF"),
        ("table17_nuscenes_3d_lkf_accuracy.csv", "nuScenes_3D", "LKF"),
        ("table18_nuscenes_3d_ekf_accuracy.csv", "nuScenes_3D", "EKF"),
    ]
    os.makedirs(OCSV, exist_ok=True)
    for fname, ds, flt in specs:
        sub = [r for r in seq_rows if r["Dataset"] == ds and r["Filter"] == flt]
        with open(os.path.join(OCSV, fname), "w", newline="", encoding="utf-8") as fout:
            wr = csv.writer(fout)
            wr.writerow(list(seq_rows[0].keys()))
            for r in sub:
                wr.writerow(list(r.values()))
    print("SUCCESS: Tables 11..18 (Sequence Accuracy) exported.")

export_sequence_accuracy_tables()
