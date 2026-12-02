# Batch 7 — Original LKF Scheduler Scaling

## Objective

Extend the Batch 6 three-way original LKF comparison across multiple
worker configurations.

The execution paths remain:

1. Sequential original LKF.
2. OperationDAG track-level scheduling.
3. ReadyQueue track-level scheduling.

No filter equation is changed.

## Worker configurations

The sweep uses:

- 1 worker
- 2 workers
- 4 workers
- 8 workers
- 0 workers, meaning the scheduler's automatic/default worker behavior

The automatic configuration is reported as `workers=0` in the CSV.
It must not be silently interpreted as a fixed worker count.

## Workload

The default maximum workload is 256 tracks.

The benchmark uses its existing candidate sizes up to that maximum.
Each configuration uses three warm-up iterations and eleven measured
repetitions by default.

## Timing

The existing Batch 6 timing methodology is retained:

- Initial track-vector copying is outside the timed region.
- Track-level task creation is inside the timed region.
- OperationDAG construction is inside the timed region.
- Scheduler execution and synchronization are inside the timed region.
- Median, minimum, and maximum wall-clock times are recorded.

## Correctness

The existing benchmark checks numerical equivalence against the
sequential result, finite values, covariance symmetry, and checksum
agreement.

The analysis script additionally checks that each track-count/worker
group contains exactly one row for each of the three execution paths
and that their checksums agree within tolerance.

## Outputs

Directory:

`benchmarks/results/scheduler_sweep/`

Raw files:

- `original_lkf_workers_1.csv`
- `original_lkf_workers_2.csv`
- `original_lkf_workers_4.csv`
- `original_lkf_workers_8.csv`
- `original_lkf_workers_auto.csv`

Aggregate:

- `original_lkf_scheduler_sweep_all_workers.csv`

Report:

- `original_lkf_scheduler_sweep_report.md`

## Reproduction

```powershell
.\scripts\run\run_original_lkf_scheduler_sweep.ps1 `
    -Warmups 3 `
    -Repetitions 11 `
    -MaxTracks 256
```

## Interpretation

Speedup is sequential median time divided by scheduler median time.

A value below 1.0 means the scheduler is slower than sequential execution.

A scheduler may be slower even when it uses multiple workers. This is a
valid experimental result and must be retained.

This experiment does not measure GPU execution, energy, battery usage,
or CPU/GPU crossover behavior.

Track-level scheduling and scalar-operation-level DAG execution are
different parallelization strategies. They must not be conflated.

## Git discipline

The scripts do not stage, commit, or push files automatically.

Review the generated source, scripts, CSV files, and report before
publishing them.