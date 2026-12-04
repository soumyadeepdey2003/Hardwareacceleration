#!/usr/bin/env python3

import csv
import math
import sys
from pathlib import Path
from collections import defaultdict

path = Path(
    sys.argv[1] if len(sys.argv) > 1
    else "benchmarks/results/raw/original_lkf_cpu_benchmark.csv"
)

if not path.exists():
    raise SystemExit("[FAIL] CSV does not exist.")

required = {
    "timestamp",
    "hostname",
    "cpu_model",
    "compiler",
    "optimization",
    "implementation",
    "tracks",
    "workers",
    "repetition",
    "elapsed_ms",
    "updates_per_second",
    "checksum",
    "validation"
}

groups = defaultdict(dict)

with path.open(newline="") as file:
    reader = csv.DictReader(file)

    if not required.issubset(reader.fieldnames or []):
        raise SystemExit("[FAIL] CSV columns do not match the schema.")

    rows = list(reader)

if not rows:
    raise SystemExit("[FAIL] CSV contains no measurements.")

for index, row in enumerate(rows, 1):
    implementation = row["implementation"]

    if implementation not in {"sequential", "dag_parallel"}:
        raise SystemExit(f"[FAIL] Unknown implementation at row {index}.")

    if row["validation"] != "PASS":
        raise SystemExit(f"[FAIL] Numerical validation failed at row {index}.")

    tracks = int(row["tracks"])
    elapsed = float(row["elapsed_ms"])
    throughput = float(row["updates_per_second"])
    checksum = float(row["checksum"])

    if tracks <= 0 or elapsed <= 0:
        raise SystemExit(f"[FAIL] Invalid workload or time at row {index}.")

    if not all(map(math.isfinite, [elapsed, throughput, checksum])):
        raise SystemExit(f"[FAIL] Non-finite value at row {index}.")

    expected_throughput = tracks / (elapsed / 1000.0)

    if not math.isclose(
        throughput,
        expected_throughput,
        rel_tol=1e-6
    ):
        raise SystemExit(f"[FAIL] Throughput mismatch at row {index}.")

    key = (tracks, int(row["repetition"]))

    if implementation in groups[key]:
        raise SystemExit(f"[FAIL] Duplicate implementation for {key}.")

    groups[key][implementation] = checksum

for key, implementations in groups.items():
    if set(implementations) != {"sequential", "dag_parallel"}:
        raise SystemExit(f"[FAIL] Incomplete implementation pair: {key}")

    a = implementations["sequential"]
    b = implementations["dag_parallel"]

    tolerance = 2e-8 * max(1.0, abs(a), abs(b))

    if abs(a - b) > tolerance:
        raise SystemExit(f"[FAIL] Checksum mismatch: {key}")

print("===== CSV INTEGRITY VALIDATION =====")
print(f"Records checked: {len(rows)}")
print(f"Workload/repetition pairs: {len(groups)}")
print("[PASS] CSV schema.")
print("[PASS] Finite measurements.")
print("[PASS] Throughput consistency.")
print("[PASS] Sequential/parallel checksum agreement.")
