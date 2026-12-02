# Original LKF Benchmark Protocol

## 1. Objective

Establish reproducible performance measurements for the validated
Original LKF implementation.

This protocol does not change the mathematical algorithm.

## 2. Implementations

The initial comparison must distinguish:

1. Original sequential CPU LKF.
2. Original parallel CPU LKF.
3. Original GPU LKF, after its independent correctness validation.
4. Adaptive implementation, after its backend-selection methodology
   has been verified against the research report.

## 3. Workload configuration

Preserve the requested workload sequence:

- 1
- 10
- 100
- 1,000
- 10,000
- 100,000
- 250,000
- 500,000
- 1,000,000
- 2,000,000
- 5,000,000
- 10,000,000

Extend the workload only after memory requirements have been estimated.

Do not silently remove requested workload sizes.

Unsafe workloads must be recorded as skipped with a reason.

## 4. Measurement procedure

For every configuration:

1. Initialize input data outside the timed region.
2. Verify that all implementations receive equivalent input.
3. Execute warm-up iterations.
4. Execute repeated measurements.
5. Record individual durations.
6. Calculate median, mean, minimum and standard deviation.
7. Verify output checksums.
8. Record validation status.

Use at least two warm-up iterations and nine measured repetitions
as the initial experimental configuration.

Do not discard anomalous results without documenting the reason.

## 5. GPU timing

Keep these measurements separate:

- Kernel-only execution time.
- Host-to-device transfer time.
- Device-to-host transfer time.
- Allocation and setup time.
- Synchronization time.
- End-to-end execution time.

Never compare GPU kernel-only timing against complete CPU execution
and describe it as an equivalent comparison.

## 6. CPU timing

Record:

- Sequential execution time.
- Parallel execution time.
- OpenMP thread count.
- Compiler and optimization flags.
- CPU model.
- Workload size.
- Warm-up count.
- Repetition count.

## 7. Memory

Estimate:

- Input memory.
- State memory.
- Covariance memory.
- Output memory.
- Temporary buffers.
- GPU memory requirements.

Do not blindly allocate very large workloads.

## 8. Correctness

Performance results are accepted only when:

- Input data is equivalent.
- Output values are finite.
- Numerical tolerance is satisfied.
- Output checksums are recorded.
- Reference validation remains passed.

## 9. CPU/GPU crossover

Never invent a universal crossover threshold.

Use measurements to identify the interval in which backend performance
changes.

Perform additional measurements within that interval.

If the GPU does not win within the tested range, report that result.

## 10. Reporting

Every benchmark result must include:

- Timestamp.
- Hardware.
- Compiler.
- Software configuration.
- Algorithm version.
- Workload.
- Timing methodology.
- Repetitions.
- Median.
- Mean.
- Standard deviation.
- Throughput.
- Numerical validation.
- Notes and limitations.

## 11. Research integrity

A successful build is not proof of correctness.

A successful correctness test is not proof of performance.

A faster implementation is not automatically mathematically equivalent.

All three properties must be established independently.