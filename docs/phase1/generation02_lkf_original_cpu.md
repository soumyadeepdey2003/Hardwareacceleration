# Phase 1 — Generation 2: Original LKF CPU Core

## Scope

This generation establishes the conventional constant-velocity LKF CPU
data structures and implements its first three mathematical stages.

## State

X = [x, y, z, vx, vy, vz]^T

## Covariance representation

P = [ A  C  ]
    [ C' D  ]

A and D are symmetric 3x3 matrices. C is a general 3x3 matrix.

## Stage 1: State prediction

x(-) = x(+) + dt * v(+)

v(-) = v(+)

## Stage 2: Covariance prediction

A(-) = A(+) + dt(C + C') + dt^2 D + Qpp

C(-) = C(+) + dt D + Qpv

D(-) = D(+) + Qvv

For white acceleration noise with standard deviation sigma:

Qpp = sigma^2 * dt^4 / 4

Qpv = sigma^2 * dt^3 / 2

Qvv = sigma^2 * dt^2

## Stage 3: Innovation

y = z - x_position(-)

## Numerical safeguards

- Reject negative time intervals.
- Reject negative acceleration noise standard deviation.
- Reject non-finite inputs.
- Reject non-finite intermediate results.
- Commit outputs only after successful calculation.

## Validation

The smoke test checks state prediction, block covariance prediction,
process noise, Cartesian innovation and invalid input rejection.

## Boundaries

This generation does not implement the Kalman gain, measurement update,
Joseph covariance correction, parallel CPU execution or CUDA execution.

No performance improvement is claimed.

## Execution

Run:

powershell.exe -NoProfile -ExecutionPolicy Bypass -File ".\scripts\run\run_lkf_original_cpu_smoke.ps1"