#!/usr/bin/env python3

import csv
import statistics
from collections import defaultdict
from pathlib import Path
import sys

source = Path(
    sys.argv[1] if len(sys.argv) > 1
    else "benchmarks/results/raw/original_lkf_cpu_benchmark.csv"
)

if not source.exists():
    raise SystemExit("[ERROR] Benchmark CSV not found.")

groups = defaultdict(list)

with source.open(newline="") as file:
    for row in csv.DictReader(file):
        if row["validation"] != "PASS":
            continue

        key = (int(row["tracks"]), row["implementation"])
        groups[key].append(float(row["elapsed_ms"]))

output = Path("benchmarks/results/analysis/original_lkf_cpu_comparison.csv")
output.parent.mkdir(parents=True, exist_ok=True)

columns = [
    "tracks",
    "implementation",
    "samples",
    "median_ms",
    "minimum_ms",
    "maximum_ms",
    "throughput_updates_per_second"
]

results = []

for (tracks, implementation), values in sorted(groups.items()):
    median = statistics.median(values)

    results.append({
        "tracks": tracks,
        "implementation": implementation,
        "samples": len(values),
        "median_ms": median,
        "minimum_ms": min(values),
        "maximum_ms": max(values),
        "throughput_updates_per_second": tracks / (median / 1000.0)
    })

with output.open("w", newline="") as file:
    writer = csv.DictWriter(file, fieldnames=columns)
    writer.writeheader()
    writer.writerows(results)

print("===== ORIGINAL LKF CPU COMPARISON =====")
print(
    f"{'Tracks':>10} | {'Implementation':>16} | "
    f"{'Samples':>7} | {'Median ms':>12} | {'Throughput':>14}"
)

for row in results:
    print(
        f"{row['tracks']:10d} | "
        f"{row['implementation']:>16} | "
        f"{row['samples']:7d} | "
        f"{row['median_ms']:12.6f} | "
        f"{row['throughput_updates_per_second']:14.2f}"
    )

print(f"\n[CREATED] {output}")
print("IMPORTANT: One sample is not sufficient for a reliable median.")
