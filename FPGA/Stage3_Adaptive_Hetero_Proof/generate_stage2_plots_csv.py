#!/usr/bin/env python3
import os, sys, csv
import matplotlib; matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
LOG  = os.path.join(ROOT, "FPGA", "FPGA_result", "raw_board_logs", "stage2_permutations_telemetry.csv")
OCSV = os.path.join(ROOT, "FPGA", "FPGA_result", "csv", "stage2_permutations")
OPLT = os.path.join(ROOT, "FPGA", "FPGA_result", "plots", "stage2_permutations")

def main():
    if not os.path.exists(LOG) or os.path.getsize(LOG) == 0:
        print(f"ABORTED: Missing {LOG}"); sys.exit(1)
    os.makedirs(OCSV, exist_ok=True); os.makedirs(OPLT, exist_ok=True)
    rows = list(csv.DictReader(open(LOG, encoding="utf-8")))
    for flt in ("LKF", "EKF"):
        for var in ("Original_Baseline", "Upgraded_Lightweight"):
            sub = [r for r in rows if r["Filter"] == flt and r["Variant"] == var]
            with open(os.path.join(OCSV, f"stage2_{flt.lower()}_{var.lower()}.csv"), "w", newline="", encoding="utf-8") as f:
                w = csv.DictWriter(f, fieldnames=rows[0].keys()); w.writeheader(); w.writerows(sub)
            Ns = [int(r["Workload"]) for r in sub]
            plt.figure(figsize=(8.5, 5.0), dpi=220)
            for col, lbl, sty in [
                ("CPU_Seq_ms", "CPU Seq (1-Core)", "k--"), ("CPU_Par4_ms", "CPU Par (4-Core)", "b-o"),
                ("PS_GPU_ms", "PS-GPU (Mali-400)", "m-s"), ("PL_FPGA_128b_ms", "PL-FPGA (128b)", "g-^"),
                ("Fixed_CPU_GPU_ms", "Fixed CPU+GPU", "y-v"), ("Fixed_CPU_FPGA_ms", "Fixed CPU+FPGA", "c-d"),
                ("Fixed_GPU_FPGA_ms", "Fixed GPU+FPGA", "r-x")
            ]:
                plt.loglog(Ns, [float(r[col]) for r in sub], sty, ms=3, label=lbl)
            plt.xlabel("Object Workload (N)"); plt.ylabel("Latency (ms)")
            plt.title(f"Stage 2 SoC Permutations — {flt} ({var})")
            plt.grid(True, which="both", ls=":", alpha=0.6); plt.legend(fontsize=8, ncol=2); plt.tight_layout()
            plt.savefig(os.path.join(OPLT, f"fig_stage2_{flt.lower()}_{var.lower()}.png")); plt.close()
if __name__ == "__main__": main()
