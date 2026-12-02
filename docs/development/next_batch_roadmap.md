# LKF/EKF Development Roadmap

## Current milestone

Original LKF correctness validation.

Status: PASSED according to the latest supplied terminal output.

## Stage 1 - Original LKF benchmark infrastructure

- [x] Independent reference validation.
- [x] Operation DAG runtime validation.
- [x] Edge-case validation.
- [x] Benchmark protocol documented.
- [ ] Inspect existing benchmark source interfaces.
- [ ] Implement reproducible CPU benchmark.
- [ ] Generate raw CSV measurements.
- [ ] Validate checksums for all workloads.

## Stage 2 - Original LKF CPU analysis

- [ ] Sequential CPU baseline.
- [ ] Parallel CPU baseline.
- [ ] OpenMP thread scaling.
- [ ] Workload scaling.
- [ ] Throughput analysis.
- [ ] Median and variance analysis.

## Stage 3 - Original LKF GPU

- [ ] Inspect existing GPU implementation.
- [ ] Verify host/device interfaces.
- [ ] Validate numerical agreement.
- [ ] Measure kernel-only execution.
- [ ] Measure transfer overhead.
- [ ] Measure end-to-end execution.
- [ ] Check memory requirements.

## Stage 4 - Adaptive Original LKF

- [ ] Inspect report methodology.
- [ ] Calibrate CPU and GPU costs.
- [ ] Identify measured crossover.
- [ ] Implement backend selection.
- [ ] Validate backend equivalence.
- [ ] Test unseen workload sizes.

## Stage 5 - Upgraded LKF

- [ ] Extract exact upgraded equations from report.
- [ ] Map equations to implementation.
- [ ] Inspect existing upgraded CPU source.
- [ ] Inspect existing upgraded GPU source.
- [ ] Preserve mathematical behavior.
- [ ] Create independent numerical reference.
- [ ] Validate CPU implementation.
- [ ] Validate GPU implementation.
- [ ] Benchmark upgraded implementations.

## Stage 6 - EKF

- [ ] Extract EKF state and measurement models.
- [ ] Extract Jacobians and covariance equations.
- [ ] Inspect conventional EKF implementations.
- [ ] Inspect upgraded EKF implementations.
- [ ] Build independent numerical validation.
- [ ] Validate CPU and GPU.
- [ ] Benchmark and analyze.

## Stage 7 - Complete experimental evaluation

- [ ] CPU-only comparison.
- [ ] GPU-only comparison.
- [ ] CPU/GPU adaptive comparison.
- [ ] Memory analysis.
- [ ] Energy measurement where hardware permits.
- [ ] Tracking workload analysis.
- [ ] Reproducible experiment records.
- [ ] Research report updates.

## Non-negotiable rules

1. Preserve the report's mathematical methodology.
2. Do not replace upgraded algorithms blindly.
3. Do not invent benchmark measurements.
4. Do not assume GPU execution is always faster.
5. Separate kernel-only and end-to-end timing.
6. Validate numerical correctness after modifications.
7. Preserve existing research data.
8. Keep original and upgraded implementations distinct.
9. Do not confuse LKF and EKF equations.
10. Record all experimental configurations.