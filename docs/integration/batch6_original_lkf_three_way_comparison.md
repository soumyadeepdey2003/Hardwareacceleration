# Batch 6 — Original LKF Three-Way Scheduler Comparison

## Objective

Compare the same conventional original LKF update through:

1. Sequential execution.
2. OperationDAG track-level scheduling.
3. ReadyQueue track-level scheduling.

## Mathematical consistency

All three paths call the same function:

`kf::lkf::original_sequential_step(...)`

The filter equations are not reimplemented or approximated in the scheduler adapters.

The input state, covariance, measurement, and model parameters are identical.

## Parallelization granularity

This batch schedules independent tracks.

Each scheduled task performs one complete original LKF update.

The existing `original_parallel_step(...)` implementation is a separate
operation-level scalar DAG implementation. It is not silently substituted
for the track-level OperationDAG comparison in this experiment.

A separate experiment may compare that scalar DAG implementation as an
additional fourth execution path.

## Timing methodology

- Initial track-vector copying is outside the timed region.
- Scheduler task construction is inside the timed region.
- DAG construction is inside the timed region.
- Scheduler execution and synchronization are inside the timed region.
- Warm-up iterations precede measured repetitions.
- Median, minimum, and maximum wall-clock time are recorded.
- Numerical equivalence is checked for every measured run.

## Correctness requirements

- Same initial track data.
- Same measurement and model parameters.
- Same original LKF update function.
- State and covariance numerical comparison.
- Finite-value checks.
- Covariance symmetry checks.
- Checksum agreement.

## Interpretation

This experiment measures track-level CPU scheduling overhead and throughput.

It does not establish GPU acceleration, CPU/GPU crossover, energy efficiency,
or real-time performance.

A scheduler may be slower than the sequential reference. Such a result is
valid and must be retained rather than hidden.

The existing scalar-operation DAG implementation has a different task
granularity and must be evaluated separately if included in the final study.

## Output

`benchmarks/results/original_lkf_three_way_scheduler.csv`

## Reproduction

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass `
  -File ".\scripts\run\run_original_lkf_three_way.ps1" `
  -Workers 4 -Warmups 2 -Repetitions 9 -MaxTracks 128
```

## Research integrity

A successful build is not proof of correctness.

A successful correctness test is not proof of performance.

A faster scheduler microbenchmark is not proof of faster LKF execution.

All claims must be based on the measured original LKF workload.