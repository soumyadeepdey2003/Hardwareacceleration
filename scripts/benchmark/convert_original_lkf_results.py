#!/usr/bin/env python3

import csv
import subprocess
import sys
import platform
import datetime
import math
from pathlib import Path

source = Path(
    sys.argv[1] if len(sys.argv) > 1
    else "benchmarks/results/raw/original_lkf_cpu_console.log"
)

destination = Path(
    sys.argv[2] if len(sys.argv) > 2
    else "benchmarks/results/raw/original_lkf_cpu_benchmark.csv"
)

if not source.exists():
    raise SystemExit(f"[ERROR] Missing input log: {source}")

def command_first_line(command):
    try:
        return subprocess.check_output(
            command,
            text=True,
            stderr=subprocess.DEVNULL
        ).splitlines()[0]
    except Exception:
        return "Unavailable"

cpu_model = "Unknown"

try:
    for line in Path("/proc/cpuinfo").read_text().splitlines():
        if line.startswith("model name"):
            cpu_model = line.split(":", 1)[1].strip()
            break
except OSError:
    pass

compiler = command_first_line(["g++", "--version"])
timestamp = datetime.datetime.now().astimezone().isoformat()

header = [
    "tracks",
    "sequential_ms",
    "dag_parallel_ms",
    "sequential_checksum",
    "parallel_checksum"
]

benchmark_rows = []

with source.open(newline="") as file:
    for row in csv.reader(file):
        if row == header:
            continue

        if len(row) != 5:
            continue

        try:
            tracks = int(row[0])
            sequential_ms = float(row[1])
            parallel_ms = float(row[2])
            sequential_checksum = float(row[3])
            parallel_checksum = float(row[4])
        except ValueError:
            continue

        values = [
            sequential_ms,
            parallel_ms,
            sequential_checksum,
            parallel_checksum
        ]

        if tracks <= 0 or not all(math.isfinite(v) for v in values):
            raise SystemExit("[ERROR] Invalid benchmark measurement.")

        if sequential_ms <= 0 or parallel_ms <= 0:
            raise SystemExit("[ERROR] Non-positive execution time.")

        tolerance = 2e-8 * max(
            1.0,
            abs(sequential_checksum),
            abs(parallel_checksum)
        )

        validation = (
            "PASS"
            if abs(sequential_checksum - parallel_checksum) <= tolerance
            else "FAIL"
        )

        benchmark_rows.append({
            "tracks": tracks,
            "sequential_ms": sequential_ms,
            "dag_parallel_ms": parallel_ms,
            "sequential_checksum": sequential_checksum,
            "parallel_checksum": parallel_checksum,
            "validation": validation
        })

if not benchmark_rows:
    raise SystemExit("[ERROR] No valid benchmark records found.")

benchmark_rows.sort(key=lambda row: row["tracks"])

columns = [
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
]

destination.parent.mkdir(parents=True, exist_ok=True)

with destination.open("w", newline="") as file:
    writer = csv.DictWriter(file, fieldnames=columns)
    writer.writeheader()

    for row in benchmark_rows:
        for implementation, elapsed, checksum in [
            (
                "sequential",
                row["sequential_ms"],
                row["sequential_checksum"]
            ),
            (
                "dag_parallel",
                row["dag_parallel_ms"],
                row["parallel_checksum"]
            )
        ]:
            writer.writerow({
                "timestamp": timestamp,
                "hostname": platform.node(),
                "cpu_model": cpu_model,
                "compiler": compiler,
                "optimization": "-O2",
                "implementation": implementation,
                "tracks": row["tracks"],
                "workers": 0,
                "repetition": 1,
                "elapsed_ms": f"{elapsed:.9f}",
                "updates_per_second": f"{row['tracks'] / (elapsed / 1000):.6f}",
                "checksum": f"{checksum:.12f}",
                "validation": row["validation"]
            })

failed = [
    row for row in benchmark_rows
    if row["validation"] != "PASS"
]

print("===== CSV CONVERSION =====")
print(f"Source: {source}")
print(f"Destination: {destination}")
print(f"Workloads: {len(benchmark_rows)}")
print(f"CSV records: {len(benchmark_rows) * 2}")
print(f"Checksum validation failures: {len(failed)}")

if failed:
    raise SystemExit("[FAIL] Sequential/parallel checksums disagree.")

print("[PASS] CSV generation and checksum validation.")
print("NOTE: Each record represents one observed run, not a repeated trial.")
