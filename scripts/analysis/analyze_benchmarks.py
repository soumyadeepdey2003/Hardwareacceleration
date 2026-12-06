import argparse
import csv
import math
import statistics
from pathlib import Path

TIME_COLUMNS = (
    "cpu_ms",
    "gpu_kernel_ms",
    "gpu_end_to_end_ms",
)

def number(row, key):
    try:
        value = float(row[key])
        return value if math.isfinite(value) and value > 0 else None
    except (KeyError, ValueError, TypeError):
        return None

def analyze(path):
    with path.open("r", newline="", encoding="utf-8-sig") as handle:
        rows = list(csv.DictReader(handle))

    if not rows:
        raise ValueError(f"No benchmark rows in {path}")

    print(f"\nFile: {path}")
    print(f"Rows: {len(rows)}")

    for column in TIME_COLUMNS:
        values = [v for row in rows if (v := number(row, column)) is not None]
        if not values:
            print(f"{column}: no valid measurements")
            continue

        print(
            f"{column}: "
            f"mean={statistics.mean(values):.6f} ms, "
            f"median={statistics.median(values):.6f} ms, "
            f"min={min(values):.6f} ms, "
            f"max={max(values):.6f} ms"
        )

    ratios = []
    for row in rows:
        cpu = number(row, "cpu_ms")
        gpu = number(row, "gpu_end_to_end_ms")
        if cpu and gpu:
            ratios.append(cpu / gpu)

    if ratios:
        print(f"CPU/GPU end-to-end ratio: {statistics.mean(ratios):.4f}")
        print("Interpretation: ratio > 1 means GPU was faster.")

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("csv_files", nargs="+", type=Path)
    args = parser.parse_args()

    for path in args.csv_files:
        if not path.is_file():
            print(f"SKIP: file not found: {path}")
            continue
        try:
            analyze(path)
        except (OSError, csv.Error, ValueError) as exc:
            print(f"ERROR: {path}: {exc}")

if __name__ == "__main__":
    main()
