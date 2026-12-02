# Original LKF — independent numerical validation gate

## Purpose

This validation layer compares the existing conventional sequential CPU
implementation and operation-DAG CPU implementation against an independent
full-matrix reference.

The reference is deliberately kept under `tests/`. It is a validation oracle,
not a replacement production implementation.

## Mathematical contract

The reference follows the conventional constant-velocity LKF:

- State: `[x, y, z, vx, vy, vz]^T`
- Transition: `x(-) = F*x(+)`
- Covariance prediction: `P(-) = F*P(+)*F^T + Q`
- Measurement: `z = H*x + noise`
- Innovation: `y = z - H*x(-)`
- Innovation covariance: `S = H*P(-)*H^T + R`
- Gain: `K = P(-)*H^T*S^-1`
- State correction: `x(+) = x(-) + K*y`
- Covariance correction: Joseph form

The process-noise coefficients are:

- q_pp = acceleration_variance * dt^4 / 4
- q_pv = acceleration_variance * dt^3 / 2
- q_vv = acceleration_variance * dt^2

The reference uses general matrix multiplication and an independent
Gauss-Jordan inverse with partial pivoting.

## Tests

The new reference test performs 100 deterministic randomized cases. Each
initial covariance and measurement covariance is generated as L*L^T, giving
positive-definite test matrices.

The test compares every state and covariance element from:

1. Independent reference
2. Conventional sequential CPU implementation
3. Operation-DAG CPU implementation

It also checks covariance symmetry, finite output, prediction-only updates,
invalid parameters, non-finite measurements, singular innovation covariance,
and failure atomicity.

## Run

From the repository root:

    .\scripts\run\run_original_lkf_full_validation.ps1

The runner builds and executes the existing DAG runtime test, existing LKF
validation, existing LKF edge-case test, and the new independent reference
test.

## Interpretation

A successful run establishes numerical agreement for the tested inputs. It
does not establish that the operation-DAG implementation is faster.

Do not proceed to performance comparisons or additional algorithm variants
until the validation gate passes. Keep the original equations unchanged.