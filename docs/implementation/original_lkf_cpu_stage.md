# Original LKF CPU stage — validation and benchmark

## Scope

This stage validates the existing conventional sequential LKF and its
operation-level CPU DAG implementation.

It does not replace the filter equations, add an adaptive CPU/GPU threshold,
or claim GPU acceleration.

## Dependency correctness fix

A scalar binary operation may consume the same producer task as both operands.
For example:

    u * u

The scalar graph must list that producer only once in its dependency vector.
The arithmetic operation still reads both operands.

The generic OperationDAG continues to reject duplicate dependency identifiers.
A duplicate entry in a dependency list is a graph-construction error.

## Validation

Run:

    .\scripts\run\run_original_lkf_validation.ps1

The suite checks:

- DAG ordering and dependent-task execution.
- Duplicate and invalid dependency rejection.
- Empty-operation rejection.
- Worker exception propagation.
- Sequential/parallel numerical agreement.
- Missing-measurement prediction.
- Singular innovation handling.
- Invalid parameter handling.
- Non-finite measurement handling.
- No partial state/covariance commit on tested failure paths.

## Benchmark

Run:

    .\scripts\run\run_original_lkf_benchmark.ps1 --workers 4 --repetitions 3 --max-tracks 16

The benchmark writes:

    benchmarks/results/original_lkf_cpu_benchmark.csv

It reports median wall-clock time and update throughput for the sequential
and operation-DAG CPU implementations.

Initial track-vector copying is outside the timed region. Per-track DAG
construction, worker creation, arithmetic execution, and synchronization
are inside the timed region.

This is an end-to-end CPU comparison for these implementations, not a
kernel-only measurement.

The benchmark verifies numerical equivalence for every measured workload.

Do not infer that the DAG version is faster merely because it exposes
parallel operations. Thread-management and dependency-scheduling overhead
may dominate for these small filters.

Preserve the raw CSV and rerun on each target machine.