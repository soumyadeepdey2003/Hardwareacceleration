# Operation DAG Benchmark Protocol

## Objective

Measure the overhead and execution performance of the atomic
operation scheduler against ordinary sequential execution.

## Task definition

Each DAG node represents one independent multiplication.

The benchmark is deliberately synthetic. It measures scheduler
overhead and does not represent a complete Kalman filter.

## Measurements

1. Sequential execution time.
2. DAG construction time.
3. DAG execution time.
4. DAG total time including construction.
5. Numerical checksum.

## Workloads

64, 256, 1024, 4096 and 8192 operations.

## Repetitions

Nine measured repetitions per workload, after warm-up.

Median latency is reported.

## Correctness

Sequential and DAG checksums must match.

## Interpretation

The DAG implementation may be slower for small operations because
thread creation, task management, synchronization and scheduling
have nonzero costs.

A slower result is not a failed experiment.

It indicates that operation-level scheduling must be evaluated
against the arithmetic workload and execution architecture.

## Important limitations

- This experiment evaluates CPU scheduling only.
- It does not evaluate CUDA.
- It does not evaluate GPU memory transfers.
- It does not represent LKF/EKF numerical complexity.
- It does not establish a CPU/GPU crossover point.
- It does not establish a production scheduling policy.

The measured results must not be presented as Kalman filter
performance results.
