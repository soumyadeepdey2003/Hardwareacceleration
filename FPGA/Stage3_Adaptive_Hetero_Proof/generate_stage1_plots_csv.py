#!/usr/bin/env python3
import os, sys, csv
import matplotlib; matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
LOG  = os.path.join(ROOT, "FPGA", "FPGA_result", "raw_board_logs", "stage1_pl_dataline_telemetry.csv")
OCSV = os.path.join(ROOT, "FPGA", "FPGA_result", "csv", "stage1_pl")
OPLT = os.path.join(ROOT, "FPGA", "FPGA_result", "plots", "stage1_pl")

def main():
    if not os.path.exists(LOG) or os.path.getsize(LOG) == 0:
        print(f"ABORTED: Missing {LOG}"); sys.exit(1)
    os.makedirs(OCSV, exist_ok=True); os.makedirs(OPLT, exist_ok=True)
    rows = list(csv.DictReader(open(LOG, encoding="utf-8")))
    for flt in ("LKF", "EKF"):
        sub = [r for r in rows if r["Filter"] == flt]
        with open(os.path.join(OCSV, f"stage1_dataline_{flt.lower()}.csv"), "w", newline="", encoding="utf-8") as f:
            w = csv.DictWriter(f, fieldnames=rows[0].keys()); w.writeheader(); w.writerows(sub)
        plt.figure(figsize=(8.2, 4.8), dpi=220)
        for bits, mk in [(32,"o"), (64,"s"), (128,"^"), (256,"d")]:
            br = [r for r in sub if int(r["DataLine_Bits"]) == bits]
            plt.loglog([int(r["Workload"]) for r in br], [float(r["Upg_PL_Total_ms"]) for r in br], marker=mk, ms=3, label=f"{bits}-bit DataLine ({bits//32} Lanes)")
        plt.xlabel("Object Workload (N)"); plt.ylabel("PL-FPGA Latency (ms)")
        plt.title(f"Stage 1 Pure PL-FPGA Data-Line Width Scaling ({flt})")
        plt.grid(True, which="both", ls=":", alpha=0.6); plt.legend(); plt.tight_layout()
        plt.savefig(os.path.join(OPLT, f"fig_stage1_dataline_{flt.lower()}.png")); plt.close()
if __name__ == "__main__": main()
