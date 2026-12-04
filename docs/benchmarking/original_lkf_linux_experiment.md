# Original LKF Linux Experiment

## Experimental objectives

Measure the Original LKF sequential and OperationDAG
parallel CPU implementations.

## Measurements

- Sequential execution time.
- OperationDAG execution time.
- Updates per second.
- Numerical equivalence.
- Output checksum.
- Worker count.
- Repetition count.

## Initial configuration

Warm-up and repetition policy will be recorded
with the actual benchmark implementation.

Initial safe workload:

8 tracks maximum.

## Timing interpretation

The OperationDAG timing includes graph construction,
worker scheduling, arithmetic execution and synchronization.

It must not be interpreted as arithmetic-only execution.

## Future work

1. Expand workload sizes.
2. Introduce warm-up measurements.
3. Record individual repetitions.
4. Calculate mean and standard deviation.
5. Record CPU thread scaling.
6. Measure memory requirements.
7. Analyze scheduling overhead.
8. Compare CPU implementations.
9. Validate checksums.
10. Prepare GPU comparison.

No benchmark result should be fabricated.
