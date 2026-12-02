# Batch 8 - Original LKF CPU Batch Execution

## Objective

Compare two CPU execution paths for independent original LKF track updates:

1. Sequential batch execution.
2. OpenMP track-level execution with static scheduling.

Both paths invoke the same existing `original_sequential_step()` function.
The LKF mathematical update is not reimplemented in the batch scheduler.

## Input organization

The batch contains:

- One `Track` per active object.
- One `Measurement` per track.
- One shared `Parameters` object.

Track `i` is updated using measurement `i`.

This benchmark assumes that track-to-measurement association has already
been performed. It does not implement detection or data association.

## Transactional behavior

Both batch functions first operate on a candidate copy of the input tracks.

The caller's original track vector is replaced only if every update succeeds.

If any individual update fails, the function returns false and leaves the
original vector unchanged.

This behavior is intentionally tested using invalid measurements.

## Parallelization strategy

The OpenMP implementation parallelizes the independent track loop.

It uses static scheduling to reduce dynamic work-dispatch overhead for
uniform per-track LKF updates.

The requested worker count is bounded by the number of tracks.

If OpenMP is unavailable at compile time, the function falls back to
sequential execution. The benchmark records whether OpenMP was compiled in.

## Timing methodology

- Initial benchmark input generation is outside the timed region.
- The common working-copy construction is outside the timed region.
- The batch API's internal transactional copy is inside the timed region.
- OpenMP team creation, scheduling, synchronization, and completion are
  inside the timed region.
- Warm-up iterations precede measured repetitions.
- Median, minimum, and maximum time are recorded.
- Numerical equivalence is checked after every measured run.

The timing therefore measures the cost of the complete batch API after
the benchmark has prepared its working input.

## Correctness requirements

- Identical initial tracks.
- Identical per-track measurements.
- Identical model parameters.
- Same original LKF update function.
- State-vector comparison.
- Covariance comparison.
- Finite-value validation.
- Covariance symmetry validation.
- Checksum agreement.
- Transactional failure validation.

## Relationship to the scheduler experiment

The previous scheduler comparison measured the overhead of creating and
dispatching track tasks through OperationDAG and ReadyQueue.

This batch investigates a different CPU strategy: a parallel loop over
independent tracks using OpenMP static scheduling.

The approaches have different runtime and task-management costs. Their
results must not be combined as if they were the same scheduler.

## Interpretation

OpenMP is not assumed to be faster.

For small workloads, parallel-region and synchronization overhead may
make sequential execution faster.

For larger workloads, parallel execution may become beneficial depending
on CPU core count, memory bandwidth, compiler, and per-track computation.

The measured crossover, if any, must be derived from the CSV results.

No universal worker count or workload threshold is assumed.

## Scope exclusions

This batch does not implement:

- CUDA kernels.
- GPU memory transfers.
- CPU-GPU backend selection.
- Jetson Orin Nano execution.
- FPGA or SoC execution.
- EKF updates.
- Detection or track association.
- Energy measurement.

These are separate implementation and evaluation stages.

## Output

`benchmarks/results/original_lkf_cpu_batch.csv`

## Reproduction

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass `
  -File ".\scripts\run\run_original_lkf_cpu_batch.ps1" `
  -Workers 4 -Warmups 3 -Repetitions 11 -MaxTracks 10000
```

## Research integrity

A successful build is not proof of correctness.

A successful correctness test is not proof of acceleration.

A faster CPU batch result does not establish GPU acceleration or
CPU-GPU crossover.

All performance conclusions must be based on the measured results
from the actual machine.