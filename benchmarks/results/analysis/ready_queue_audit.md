# Ready-Queue Benchmark Integrity Audit

## Audit status

PASSED

## Input

E:\LKF--EKF\benchmarks\results\raw\ready_queue_scheduler.csv

## Dataset

- Benchmark records: 32
- Distinct workload configurations: 8
- Complete-task checks: PASSED
- Speedup arithmetic checks: PASSED
- Cross-thread checksum checks: PASSED

## Highest measured speedup

- Tasks: 256
- Work per task: 10000
- Threads: 4
- Speedup: 2.39066788655078

## Lowest measured speedup

- Tasks: 64
- Work per task: 1000
- Threads: 2
- Speedup: 0.144048521607278

## Interpretation

These results describe the ready-queue scheduler microbenchmark only.

They do not establish complete LKF/EKF acceleration.

The benchmark uses three repetitions. Results should be treated as exploratory,
particularly for sub-millisecond measurements.

A future performance study should increase repetitions, introduce warm-up
runs, and compare the scheduler against the existing OperationDAG implementation.

## Generated output

- ready_queue_audited.csv
- ready_queue_audit.md
