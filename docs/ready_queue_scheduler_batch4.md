# Batch 4 — Scheduler Reliability and Benchmark Integrity

## Purpose

This batch independently strengthens the ready-queue scheduler introduced
in Batch 3.

No original LKF/EKF mathematical equation is modified.

No existing scheduler or filtering source file is overwritten.

## 1. Stress validation

File:

tests/common/ready_queue_scheduler_stress_test.cpp

The test constructs 12 layers with 24 tasks per layer.

Total tasks: 288.

Each task in a layer depends on all tasks in the preceding layer.

The test checks:

- Correct dependency ordering.
- Exactly-once execution.
- Completion of every task.
- Absence of dependency violations.
- Repeated execution under different worker counts.

Worker configurations:

1, 2, 4, 8 and automatic hardware concurrency.

Each configuration executes ten independent repetitions.

## 2. Benchmark integrity

File:

scripts/diagnostics/audit_ready_queue_benchmark.ps1

The auditor checks:

- Required CSV columns.
- Complete task execution.
- Positive execution times.
- Correct speedup calculations.
- Consistent checksums across worker configurations.

Outputs:

benchmarks/results/analysis/ready_queue_audited.csv

benchmarks/results/analysis/ready_queue_audit.md

## 3. Interpretation boundaries

The scheduler microbenchmark is not a filtering benchmark.

The existing results cannot establish:

- Faster original LKF.
- Faster lightweight LKF.
- Faster original EKF.
- Faster lightweight EKF.
- Lower energy consumption.
- Lower memory requirements.

These require independent measurements of complete filtering workloads.

## 4. Next integration requirements

Before choosing a scheduler for the actual tracking workload:

1. Compare OperationDAG and ready-queue scheduling.
2. Compare both with sequential execution.
3. Measure scheduling overhead.
4. Preserve track-level independence.
5. Preserve dependencies inside each filter update.
6. Verify identical numerical outputs.
7. Measure multiple track counts.
8. Include end-to-end latency.

The sequential original LKF remains the numerical baseline.

The original and lightweight algorithms must remain separate.

## 5. Reproduction

From the repository root:

powershell.exe -NoProfile -ExecutionPolicy Bypass -File ".\scripts\run\run_ready_queue_batch4.ps1"

No machine-wide execution-policy change is required.
