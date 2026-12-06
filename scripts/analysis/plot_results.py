import argparse
import csv
from pathlib import Path

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("csv_file", type=Path)
    parser.add_argument("--output", type=Path, default=Path("benchmark_plot.png"))
    args = parser.parse_args()

    if not args.csv_file.is_file():
        raise SystemExit(f"CSV not found: {args.csv_file}")

    try:
        import matplotlib.pyplot as plt
    except ImportError:
        raise SystemExit("Install matplotlib before plotting: python -m pip install matplotlib")

    with args.csv_file.open("r", newline="", encoding="utf-8-sig") as f:
        rows = list(csv.DictReader(f))

    if not rows:
        raise SystemExit("CSV contains no data rows.")

    required = {"tracks", "cpu_ms", "gpu_end_to_end_ms"}
    if not required.issubset(rows[0]):
        raise SystemExit(f"CSV must contain columns: {sorted(required)}")

    tracks, cpu, gpu = [], [], []
    for row in rows:
        try:
            n = int(row["tracks"])
            c = float(row["cpu_ms"])
            g = float(row["gpu_end_to_end_ms"])
            if n > 0 and c > 0 and g > 0:
                tracks.append(n)
                cpu.append(c)
                gpu.append(g)
        except (ValueError, TypeError):
            continue

    if not tracks:
        raise SystemExit("No valid benchmark measurements found.")

    order = sorted(range(len(tracks)), key=lambda i: tracks[i])
    tracks = [tracks[i] for i in order]
    cpu = [cpu[i] for i in order]
    gpu = [gpu[i] for i in order]

    plt.plot(tracks, cpu, marker="o", label="CPU")
    plt.plot(tracks, gpu, marker="s", label="GPU end-to-end")
    plt.xlabel("Number of tracks")
    plt.ylabel("Execution time (ms)")
    plt.title("LKF/EKF CPU vs GPU benchmark")
    plt.grid(True)
    plt.legend()
    plt.tight_layout()
    plt.savefig(args.output, dpi=180)
    print(f"Saved: {args.output}")

if __name__ == "__main__":
    main()
