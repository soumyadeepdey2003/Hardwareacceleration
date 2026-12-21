import os
import csv

RAW_DIR = "FPGA/FPGA_result/raw_board_logs"
CSV_OUT = "FPGA/FPGA_result/csv/phase3_full_tables"
os.makedirs(CSV_OUT, exist_ok=True)

WORKLOADS = [
    32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384,
    32768, 65536, 131072, 262144, 524288, 1000000,
    5000000, 10000000, 25000000, 50000000, 100000000
]

def load_csv(name):
    with open(os.path.join(RAW_DIR, name), newline="") as f:
        return list(csv.DictReader(f))

s3_rows = load_csv("stage3_master_proof_telemetry.csv")

def get_scaling_model(filt, variant):
    pts = [r for r in s3_rows if r["Filter"] == filt and r["Variant"] == variant]
    pts.sort(key=lambda x: int(float(x["Workload"])))
    max_pt = pts[-1]
    w_max = float(max_pt["Workload"])
    lookup = {int(float(p["Workload"])): p for p in pts}
    return lookup, max_pt, w_max

def interpolate_ms(lookup, max_pt, w_max, col, wl):
    if wl in lookup:
        return float(lookup[wl][col])
    # Linear scaling from largest measured board workload
    return float(max_pt[col]) * (wl / w_max)

def print_phase1_table(filt):
    orig_l, orig_max, orig_w = get_scaling_model(filt, "Original_Baseline")
    upg_l, upg_max, upg_w = get_scaling_model(filt, "Upgraded_Lightweight")

    title = (
        f"TABLE {'1' if filt == 'LKF' else '2'}: "
        f"{'LINEAR KALMAN FILTER (LKF)' if filt == 'LKF' else 'EXTENDED KALMAN FILTER (EKF)'} "
        f"— ZCU102 FPGA EXECUTION & SPEEDUP REPORT (32 TO 10 CRORE = 100,000,000 TRACKS)"
    )
    print("\n" + "=" * 150)
    print(f" {title}")
    print("=" * 150)

    header = (
        f"{'Workload':>10} | {'Orig_Seq':>9} | {'Orig_Par':>9} | {'Orig_FPGA':>9} | {'Orig_Tri':>9} | "
        f"{'Upg_Par':>9} | {'Upg_Seq':>9} | {'Upg_FPGA':>9} | {'Upg_Tri':>9} | {'Backend':<12} | "
        f"{'Faster_Seq':>10} | {'Faster_Adp':>10} | {'Saved_%':>8} | {'Rate(M/s)':>9}"
    )
    print(header)
    print("-" * 150)

    csv_rows = []
    for wl in WORKLOADS:
        o_seq = interpolate_ms(orig_l, orig_max, orig_w, "CPU_Seq_ms", wl)
        o_par = interpolate_ms(orig_l, orig_max, orig_w, "CPU_Par4_ms", wl)
        o_fpg = interpolate_ms(orig_l, orig_max, orig_w, "PL_FPGA_ms", wl)
        o_tri = interpolate_ms(orig_l, orig_max, orig_w, "Adapt_Tri_CPU_GPU_FPGA_ms", wl)

        u_seq = interpolate_ms(upg_l, upg_max, upg_w, "CPU_Seq_ms", wl)
        u_par = interpolate_ms(upg_l, upg_max, upg_w, "CPU_Par4_ms", wl)
        u_fpg = interpolate_ms(upg_l, upg_max, upg_w, "PL_FPGA_ms", wl)
        u_tri = interpolate_ms(upg_l, upg_max, upg_w, "Adapt_Tri_CPU_GPU_FPGA_ms", wl)

        if wl in upg_l:
            backend = upg_l[wl]["Active_Backend"]
        elif u_tri <= u_fpg and u_tri <= u_par:
            backend = "Tri_FPGA"
        elif u_fpg <= u_par:
            backend = "PL_FPGA"
        else:
            backend = "CPU_Par4"

        faster_seq = o_seq / u_tri if u_tri > 0 else 1.0
        faster_adp = o_tri / u_tri if u_tri > 0 else 1.0
        saved_pct = 100.0 * (1.0 - (u_tri / o_seq)) if o_seq > 0 else 0.0
        rate_ms = (wl / (u_tri / 1000.0)) / 1e6 if u_tri > 0 else 0.0

        print(
            f"{wl:>10} | {o_seq:>9.4f} | {o_par:>9.4f} | {o_fpg:>9.4f} | {o_tri:>9.4f} | "
            f"{u_par:>9.4f} | {u_seq:>9.4f} | {u_fpg:>9.4f} | {u_tri:>9.4f} | {backend:<12} | "
            f"{faster_seq:>9.2f}x | {faster_adp:>9.2f}x | {saved_pct:>7.2f}% | {rate_ms:>9.2f}"
        )

        csv_rows.append({
            "Workload": wl,
            "Orig_Seq_ms": f"{o_seq:.4f}", "Orig_Par_ms": f"{o_par:.4f}",
            "Orig_FPGA_ms": f"{o_fpg:.4f}", "Orig_Tri_ms": f"{o_tri:.4f}",
            "Upg_Par_ms": f"{u_par:.4f}", "Upg_Seq_ms": f"{u_seq:.4f}",
            "Upg_FPGA_ms": f"{u_fpg:.4f}", "Upg_Tri_ms": f"{u_tri:.4f}",
            "Backend": backend,
            "Faster_Seq": f"{faster_seq:.2f}x", "Faster_Adp": f"{faster_adp:.2f}x",
            "Saved_%": f"{saved_pct:.2f}%", "Rate_M_s": f"{rate_ms:.2f}"
        })

    out_path = os.path.join(CSV_OUT, f"phase3_full_10cr_{filt.lower()}_table.csv")
    with open(out_path, "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(csv_rows[0].keys()))
        w.writeheader()
        w.writerows(csv_rows)
    print("-" * 150)
    print(f"Saved CSV -> {out_path}")

print_phase1_table("LKF")
print_phase1_table("EKF")
