# Batch 11 — Original LKF CPU Benchmark

## Objective

Measure the original Linear Kalman Filter on the university CPU.

The following implementations remain separate:

1. Original sequential CPU.
2. Original parallel CPU using OperationDAG.

## Mathematical requirements

State:

[x, y, z, vx, vy, vz]

Measurement:

[zx, zy, zz]

The benchmark must preserve the original LKF formulation.

It must not substitute the upgraded scalar LKF.

## Benchmark requirements

- Identical initial tracks.
- Identical measurements.
- Identical covariance matrices.
- Identical process-noise parameters.
- Numerical equivalence before accepting timing results.
- Multiple repetitions.
- Median-based reporting.
- Workload scaling.
- Thread scaling.
- Finite-value checks.
- Reproducible compiler configuration.

## Timing

Record end-to-end CPU execution time.

The sequential and parallel implementations must use
identical workload data.

Do not mix scheduler microbenchmark results with
actual LKF benchmark results.

## Important

A slower parallel result is a valid result.

Do not assume that more threads necessarily improve
performance.

No performance or energy-saving claims are permitted
without measurements.

## Next stages

- Original LKF CPU scaling.
- Original LKF GPU validation.
- CPU/GPU adaptive calibration.
- Upgraded LKF numerical validation.
- EKF numerical validation.
