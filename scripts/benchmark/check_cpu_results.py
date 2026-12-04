#!/usr/bin/env python3

import csv
import sys
from pathlib import Path

path = Path(
    sys.argv[1] if len(sys.argv) > 1
    else "benchmarks/results/raw/original_lkf_cpu_benchmark.csv"
)

if not path.exists():
    raise SystemExit("Benchmark CSV does not exist.")

with path.open(newline="") as file:
    reader = csv.DictReader(file)
    rows = list(reader)

if not rows:
    raise SystemExit("No benchmark measurements found.")

required = {
    "implementation",
    "tracks",
    "elapsed_ms",
    "validation"
}

if not required.issubset(reader.fieldnames or []):
    raise SystemExit("Incorrect CSV schema.")

for index, row in enumerate(rows, 1):
    if row["validation"].upper() != "PASS":
        raise SystemExit(f"Invalid measurement at row {index}")

    if float(row["elapsed_ms"]) <= 0:
        raise SystemExit(f"Invalid timing at row {index}")

    if int(row["tracks"]) <= 0:
        raise SystemExit(f"Invalid track count at row {index}")

print(f"[PASS] {len(rows)} validated benchmark records.")
