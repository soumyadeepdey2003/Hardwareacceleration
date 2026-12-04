#!/usr/bin/env python3

import csv
import statistics
import sys
from collections import defaultdict
from pathlib import Path

source = Path(
    sys.argv[1] if len(sys.argv) > 1
    else "benchmarks/results/raw/original_lkf_cpu_benchmark.csv"
)

if not source.exists():
    raise SystemExit(f"CSV not found: {source}")

groups = defaultdict(list)

with source.open(newline="") as file:
    reader = csv.DictReader(file)

    required = {
        "implementation",
        "tracks",
        "elapsed_ms",
        "validation"
    }

    if not required.issubset(reader.fieldnames or []):
        raise SystemExit(
            "CSV does not contain the required benchmark columns."
        )

    for row in reader:
        if row["validation"].strip().upper() != "PASS":
            continue

        elapsed = float(row["elapsed_ms"])
        tracks = int(row["tracks"])

        if elapsed <= 0:
            continue

        groups[(tracks, row["implementation"])].append(elapsed)

print("===== ORIGINAL LKF CPU RESULTS =====")
print("Tracks | Implementation | Median ms | Minimum ms | Maximum ms")

for (tracks, implementation), values in sorted(groups.items()):
    print(
        f"{tracks:8d} | "
        f"{implementation:20s} | "
        f"{statistics.median(values):12.6f} | "
        f"{min(values):12.6f} | "
        f"{max(values):12.6f}"
    )

print("\nOnly successfully validated measurements are included.")
