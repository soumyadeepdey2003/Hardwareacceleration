# Batch 10 — Conventional Original LKF CUDA

## Scope

This batch implements the conventional/original constant-velocity LKF on a CUDA device. It is separate from the upgraded LKF and EKF.

State: [x, y, z, vx, vy, vz].
Measurement: Cartesian position [zx, zy, zz].
Measurement matrix: H = [I3 0].

## Algorithm

The implementation performs state prediction, covariance prediction, innovation calculation, innovation covariance construction, conventional 3x3 adjugate/determinant inversion, Kalman gain, state correction, and Joseph covariance correction.

Process noise follows the repository convention:

- q_pp = acceleration_variance * dt^4 / 4
- q_pv = acceleration_variance * dt^3 / 2
- q_vv = acceleration_variance * dt^2

One CUDA thread processes one independent track. This is a baseline mapping, not a claim of optimal GPU occupancy or throughput.

## Semantics

Missing measurements perform prediction-only updates. Invalid input, singular innovation covariance, allocation failure, or CUDA execution failure causes the batch to fail. The caller's input is never modified. Output is committed only after all tracks succeed.

## Validation

The test compares CUDA results with repeated calls to the existing sequential CPU reference for multiple batch sizes and mixed valid/missing measurements.

A CUDA-unavailable result is exit code 77 (SKIP), not PASS.

## Measurement policy

This batch does not claim a GPU crossover, energy reduction, battery saving, or performance improvement. Kernel-only and end-to-end timings must be measured separately in a later benchmark stage.

The API currently allocates and transfers buffers on each call. Persistent buffers and alternative thread mappings are future experiments, not silently included optimizations.

## Build requirement

On Windows, NVCC normally requires a supported MSVC host compiler. The runner checks for cl.exe and refuses to assume that MinGW g++ is a supported CUDA host compiler.
