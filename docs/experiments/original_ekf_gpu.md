# Original EKF GPU implementation

## Mathematical model

State:
[x, y, z, vx, vy, vz]

Measurement:
[range, azimuth, elevation]

The implementation retains the spherical nonlinear measurement model.

## Covariance

P = [ A  C ]
    [ C' D ]

A and D are symmetric. C is not assumed symmetric.

## Prediction

x(-) = F x(+)

P(-) = F P(+) F' + Q

## Measurement

h(x) = [range, azimuth, elevation]

The analytical measurement Jacobian is retained.

## Correction

Innovation covariance:
S = H P(-) H' + R

Gain:
K = P(-) H' S^-1

State:
x(+) = x(-) + K y

Covariance:
P(+) = (I-KH)P(-)(I-KH)' + KRK'

## Execution

One CUDA thread processes one independent track.

The current implementation allocates device buffers for each batch.
Persistent allocation and transfer optimization are future work.

## Validation

Compare with the original sequential CPU implementation.
Do not claim equivalence until numerical tests pass.

Kernel-only and end-to-end execution times must be recorded separately.
