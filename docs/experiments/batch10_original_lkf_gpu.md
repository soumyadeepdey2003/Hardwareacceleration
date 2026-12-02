# Batch 10 — Conventional original LKF CUDA baseline

## Scope

This batch adds a one-CUDA-thread-per-track implementation of the conventional
linear Kalman filter. The original CPU sequential implementation remains the
reference implementation. This CUDA backend is deliberately kept separate from
the upgraded/scalar-optimized LKF implementation.

## Equations retained

- Constant-velocity state transition, with position advanced by velocity.
- Prediction covariance: F P F^T + Q.
- Cartesian observation model H = [I3 0].
- Innovation covariance: S = H P^- H^T + R.
- Conventional 3x3 adjugate/determinant inverse.
- Kalman gain: K = P^- H^T S^-1.
- State correction: x = x^- + K(z - Hx^-).
- Joseph covariance correction:
  (I-KH)P^-(I-KH)^T + K R K^T.
- Invalid/missing observations use prediction-only behavior.

## Timing policy

`kernel_ms` is measured with CUDA events around the CUDA kernel.
`end_to_end_ms` is measured around the complete host API call and therefore
includes host-side packing, allocations, transfers, synchronization, and output
unpacking. These are different measurements and must not be interchanged.

## Validation policy

The GPU result is compared with the existing conventional sequential CPU
implementation for multiple batch sizes, including missing observations.
A singular innovation matrix must fail without replacing the caller's output.

## Interpretation limits

This batch does not establish a universal CPU/GPU crossover point.
No energy, power, battery-life, or cost reduction is claimed. Such claims need
separate measurements on the target hardware. The current benchmark is a
software/runtime baseline, not an energy experiment.

## Reproducibility

Record GPU model, driver, CUDA toolkit, host CPU, compiler version, warmup
count, repetition count, and power/clock settings alongside reported results.
