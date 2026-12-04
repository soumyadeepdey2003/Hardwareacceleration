# Phase 1 — Generation 3: Original LKF CPU Parallel Execution

## Objective

Add multi-track CPU parallel execution to the original LKF implementation.

## Parallelization strategy

Tracks are independent. Each worker processes separate track indices.

The internal mathematical operations for an individual track remain sequential.

## Implemented operations

1. Batch constant-velocity state prediction.
2. Batch block covariance prediction.
3. Batch Cartesian measurement innovation.

## Mathematical fidelity

The implementation calls the existing Generation 2 sequential functions.

It does not replace the original equations with an approximate or lightweight formulation.

## Scheduling

- Explicit worker count is supported.
- Worker count zero selects hardware concurrency.
- Worker count is capped by the number of tracks.
- Empty input produces empty output.
- Independent tracks use separate output elements.
- No shared covariance elements are updated concurrently.

## Failure handling

Results are computed into temporary storage.

If an individual track fails, the caller's previous output remains unchanged.

Mismatched innovation input sizes are rejected.

## Validation

The parallel implementation is compared directly against the Generation 2 sequential implementation.

Tests cover:

- State prediction agreement.
- Covariance prediction agreement.
- Innovation calculation.
- Invalid numerical input.
- Failure atomicity.
- Mismatched batch dimensions.
- Empty batches.

## Performance boundary

This generation establishes parallel correctness, not a speedup claim.

Thread creation overhead can dominate small workloads. Benchmarking and worker-pool reuse are separate engineering concerns.

## Not implemented

- Kalman gain.
- State correction.
- Joseph covariance correction.
- CUDA.
- CPU-GPU adaptive dispatch.
- Performance crossover calibration.

## Execution

powershell.exe -NoProfile -ExecutionPolicy Bypass -File ".\scripts\run\run_lkf_original_cpu_parallel_smoke.ps1"