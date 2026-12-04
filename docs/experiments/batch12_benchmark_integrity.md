# Batch 12 — Benchmark Data Integrity

## Purpose

Convert the actual original LKF CPU benchmark output into
machine-readable records.

## Inputs

benchmarks/results/raw/original_lkf_cpu_console.log

## Outputs

benchmarks/results/raw/original_lkf_cpu_benchmark.csv

benchmarks/results/analysis/original_lkf_cpu_comparison.csv

## Validation

1. CSV schema validation.
2. Finite timing and checksum validation.
3. Throughput consistency.
4. Sequential/parallel checksum agreement.
5. Paired workload records.

## Important limitations

The current original benchmark produces one measurement per
workload and implementation.

This batch does not create artificial repetitions.

The reported median is therefore only the median of available
observations, not a statistically reliable performance estimate.

The parallel implementation uses the benchmark's existing
OperationDAG execution configuration.

workers=0 denotes an unspecified/default worker count.

## Research integrity

No LKF mathematical equations are changed.

No upgraded LKF is substituted.

No EKF is substituted.

No CPU/GPU crossover is inferred.

No energy-saving or speedup claim is made.

Repeated trials, controlled warm-up, thread scaling and
end-to-end application measurements remain future work.
