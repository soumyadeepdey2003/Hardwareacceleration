# Batch 5 — LKF Scheduler Integration API Audit

## Objective

Prepare a source-grounded integration plan for comparing:

1. Original sequential LKF
2. Original LKF executed through OperationDAG
3. Original LKF executed through the ReadyQueue scheduler

## Why this batch is an audit first

The original LKF must remain mathematically faithful. A scheduler comparison is only meaningful when each implementation executes the same equations and preserves all data dependencies.

This batch discovers existing interfaces and dependencies before writing integration code. It intentionally does not assume function names, data structures, or scheduler signatures.

## Generated outputs

- `docs/integration/lkf_scheduler_api_audit.md`
- `benchmarks/results/analysis/lkf_scheduler_api_inventory.csv`

## Next engineering stage

Use the audit to build a thin integration adapter around the existing original LKF implementation. Keep the original sequential implementation as the reference.

The adapter must not silently convert the original LKF into a lightweight/scalar variant. The comparison must execute equivalent original-LKF mathematics in all three paths.

## Required validation

- Same input state, covariance, measurement, and model parameters.
- Same prediction and correction behavior.
- Same failure and rollback behavior.
- Numerical comparison against the established independent reference.
- Covariance symmetry and finite-value checks.
- Repeated deterministic tests.
- Performance measurement only after correctness passes.

## Performance interpretation

Scheduler overhead may exceed useful parallel work for a small per-track computation. A slower result is still a valid experimental result. No fixed CPU/GPU or scheduler crossover threshold will be assumed.

The existing ready-queue microbenchmark is not evidence of LKF acceleration.
