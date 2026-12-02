# Original LKF Independent Validation Record

## Validation status

PASSED according to the terminal output supplied on 2026-12-03.

This record documents that execution. It is not a substitute for
the original test logs or executable outputs.

## Validated targets

| Target | Reported result |
|---|---|
| Operation DAG runtime validation | PASSED |
| Original LKF numerical validation | PASSED |
| Original LKF edge cases | PASSED |
| Independent reference validation | PASSED |

## Operation DAG tests

- Independent roots and dependent join.
- Duplicate dependency rejection.
- Invalid dependency rejection.
- Empty operation rejection.
- Worker exception propagation.

## Original LKF numerical tests

- Matched measurement.
- Missing measurement.
- Multiple initial conditions.

## Edge-case tests

- Singular innovation handling and rollback.
- Invalid parameter handling and rollback.
- Non-finite measurement handling and rollback.

## Independent reference tests

The reported validation covered:

- 100 deterministic full-matrix reference cases.
- Sequential and operation-DAG numerical agreement.
- Prediction-only cases.
- Finite-result checks.
- Covariance symmetry checks.
- Invalid-parameter failure atomicity.
- Non-finite-measurement failure atomicity.
- Singular-innovation failure atomicity.

## Interpretation

The reported results establish an important correctness milestone
for the Original LKF components covered by these tests.

They do not establish:

- GPU correctness.
- GPU performance.
- CPU/GPU crossover.
- Energy efficiency.
- Memory efficiency.
- Real-time performance.
- Correctness of the upgraded LKF.
- Correctness of the EKF.

## Performance status

No performance claim was made by the reported validation run.

The next stage is reproducible benchmarking.

## Validation environment

Repository: E:\LKF--EKF

Compiler reported:

C:\MinGW\bin\g++.exe

Validation script:

scripts/run/run_original_lkf_full_validation.ps1

## Evidence provenance

The test outcomes in this document were transcribed from the
user-provided PowerShell execution output.

A new execution should be performed whenever the implementation
or relevant build configuration changes.