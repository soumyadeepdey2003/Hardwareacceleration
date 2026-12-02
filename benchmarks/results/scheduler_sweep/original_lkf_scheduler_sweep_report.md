# Batch 7 - Original LKF Scheduler Scaling

## Experimental scope

This experiment compares three execution paths using the original LKF update.

- Sequential original LKF
- OperationDAG track-level scheduler
- ReadyQueue track-level scheduler

No filter equations were changed.

## Validation

[PASS] All workload/worker groups contain exactly three execution paths.
[PASS] Checksums agree within the configured tolerance.

## Benchmark results

| Tracks | Workers | Path | Median ms | Updates/s | Speedup | Overhead % |
|---:|---:|---|---:|---:|---:|---:|
| 1 | 0 | operation_dag_track_tasks | 0.09840000 | 10162.60 | 0.0091 | 10833.33 |
| 1 | 0 | ready_queue_track_tasks | 0.08510000 | 11750.90 | 0.0106 | 9355.56 |
| 1 | 0 | sequential | 0.00090000 | 1111110.00 | 1.0000 | 0.00 |
| 1 | 1 | operation_dag_track_tasks | 0.17220000 | 5807.20 | 0.0052 | 19033.33 |
| 1 | 1 | ready_queue_track_tasks | 0.14050000 | 7117.44 | 0.0064 | 15511.11 |
| 1 | 1 | sequential | 0.00090000 | 1111110.00 | 1.0000 | 0.00 |
| 1 | 2 | operation_dag_track_tasks | 0.12940000 | 7727.98 | 0.0070 | 14277.78 |
| 1 | 2 | ready_queue_track_tasks | 0.10770000 | 9285.05 | 0.0084 | 11866.67 |
| 1 | 2 | sequential | 0.00090000 | 1111110.00 | 1.0000 | 0.00 |
| 1 | 4 | operation_dag_track_tasks | 0.13270000 | 7535.80 | 0.0068 | 14644.44 |
| 1 | 4 | ready_queue_track_tasks | 0.12580000 | 7949.13 | 0.0072 | 13877.78 |
| 1 | 4 | sequential | 0.00090000 | 1111110.00 | 1.0000 | 0.00 |
| 1 | 8 | operation_dag_track_tasks | 0.09050000 | 11049.70 | 0.0133 | 7441.67 |
| 1 | 8 | ready_queue_track_tasks | 0.08420000 | 11876.50 | 0.0143 | 6916.67 |
| 1 | 8 | sequential | 0.00120000 | 833333.00 | 1.0000 | 0.00 |
| 2 | 0 | operation_dag_track_tasks | 0.17120000 | 11682.20 | 0.0105 | 9411.11 |
| 2 | 0 | ready_queue_track_tasks | 0.13570000 | 14738.40 | 0.0133 | 7438.89 |
| 2 | 0 | sequential | 0.00180000 | 1111110.00 | 1.0000 | 0.00 |
| 2 | 1 | operation_dag_track_tasks | 0.09910000 | 20181.60 | 0.0333 | 2903.03 |
| 2 | 1 | ready_queue_track_tasks | 0.15480000 | 12919.90 | 0.0213 | 4590.91 |
| 2 | 1 | sequential | 0.00330000 | 606061.00 | 1.0000 | 0.00 |
| 2 | 2 | operation_dag_track_tasks | 0.16770000 | 11926.10 | 0.0107 | 9216.67 |
| 2 | 2 | ready_queue_track_tasks | 0.13220000 | 15128.60 | 0.0136 | 7244.44 |
| 2 | 2 | sequential | 0.00180000 | 1111110.00 | 1.0000 | 0.00 |
| 2 | 4 | operation_dag_track_tasks | 0.13250000 | 15094.30 | 0.0136 | 7261.11 |
| 2 | 4 | ready_queue_track_tasks | 0.14080000 | 14204.50 | 0.0128 | 7722.22 |
| 2 | 4 | sequential | 0.00180000 | 1111110.00 | 1.0000 | 0.00 |
| 2 | 8 | operation_dag_track_tasks | 0.13940000 | 14347.20 | 0.0129 | 7644.44 |
| 2 | 8 | ready_queue_track_tasks | 0.14940000 | 13386.90 | 0.0120 | 8200.00 |
| 2 | 8 | sequential | 0.00180000 | 1111110.00 | 1.0000 | 0.00 |
| 4 | 0 | operation_dag_track_tasks | 0.24210000 | 16522.10 | 0.0145 | 6817.14 |
| 4 | 0 | ready_queue_track_tasks | 0.21270000 | 18805.80 | 0.0165 | 5977.14 |
| 4 | 0 | sequential | 0.00350000 | 1142860.00 | 1.0000 | 0.00 |
| 4 | 1 | operation_dag_track_tasks | 0.10540000 | 37950.70 | 0.0323 | 3000.00 |
| 4 | 1 | ready_queue_track_tasks | 0.08800000 | 45454.50 | 0.0386 | 2488.24 |
| 4 | 1 | sequential | 0.00340000 | 1176470.00 | 1.0000 | 0.00 |
| 4 | 2 | operation_dag_track_tasks | 0.13690000 | 29218.40 | 0.0248 | 3926.47 |
| 4 | 2 | ready_queue_track_tasks | 0.17490000 | 22870.20 | 0.0194 | 5044.12 |
| 4 | 2 | sequential | 0.00340000 | 1176470.00 | 1.0000 | 0.00 |
| 4 | 4 | operation_dag_track_tasks | 0.20880000 | 19157.10 | 0.0163 | 6041.18 |
| 4 | 4 | ready_queue_track_tasks | 0.25750000 | 15534.00 | 0.0132 | 7473.53 |
| 4 | 4 | sequential | 0.00340000 | 1176470.00 | 1.0000 | 0.00 |
| 4 | 8 | operation_dag_track_tasks | 0.22700000 | 17621.10 | 0.0150 | 6576.47 |
| 4 | 8 | ready_queue_track_tasks | 0.26960000 | 14836.80 | 0.0126 | 7829.41 |
| 4 | 8 | sequential | 0.00340000 | 1176470.00 | 1.0000 | 0.00 |
| 8 | 0 | operation_dag_track_tasks | 0.43180000 | 18527.10 | 0.0153 | 6442.42 |
| 8 | 0 | ready_queue_track_tasks | 0.40490000 | 19758.00 | 0.0163 | 6034.85 |
| 8 | 0 | sequential | 0.00660000 | 1212120.00 | 1.0000 | 0.00 |
| 8 | 1 | operation_dag_track_tasks | 0.09480000 | 84388.20 | 0.0707 | 1314.93 |
| 8 | 1 | ready_queue_track_tasks | 0.17180000 | 46565.80 | 0.0390 | 2464.18 |
| 8 | 1 | sequential | 0.00670000 | 1194030.00 | 1.0000 | 0.00 |
| 8 | 2 | operation_dag_track_tasks | 0.15140000 | 52840.20 | 0.0443 | 2159.70 |
| 8 | 2 | ready_queue_track_tasks | 0.14910000 | 53655.30 | 0.0449 | 2125.37 |
| 8 | 2 | sequential | 0.00670000 | 1194030.00 | 1.0000 | 0.00 |
| 8 | 4 | operation_dag_track_tasks | 0.21580000 | 37071.40 | 0.0315 | 3073.53 |
| 8 | 4 | ready_queue_track_tasks | 0.24100000 | 33195.00 | 0.0282 | 3444.12 |
| 8 | 4 | sequential | 0.00680000 | 1176470.00 | 1.0000 | 0.00 |
| 8 | 8 | operation_dag_track_tasks | 0.38070000 | 21013.90 | 0.0176 | 5582.09 |
| 8 | 8 | ready_queue_track_tasks | 0.35940000 | 22259.30 | 0.0186 | 5264.18 |
| 8 | 8 | sequential | 0.00670000 | 1194030.00 | 1.0000 | 0.00 |
| 16 | 0 | operation_dag_track_tasks | 0.37920000 | 42194.10 | 0.0348 | 2772.73 |
| 16 | 0 | ready_queue_track_tasks | 0.37270000 | 42930.00 | 0.0354 | 2723.48 |
| 16 | 0 | sequential | 0.01320000 | 1212120.00 | 1.0000 | 0.00 |
| 16 | 1 | operation_dag_track_tasks | 0.10680000 | 149813.00 | 0.1227 | 715.27 |
| 16 | 1 | ready_queue_track_tasks | 0.10290000 | 155491.00 | 0.1273 | 685.50 |
| 16 | 1 | sequential | 0.01310000 | 1221370.00 | 1.0000 | 0.00 |
| 16 | 2 | operation_dag_track_tasks | 0.15270000 | 104781.00 | 0.0864 | 1056.82 |
| 16 | 2 | ready_queue_track_tasks | 0.13420000 | 119225.00 | 0.0984 | 916.67 |
| 16 | 2 | sequential | 0.01320000 | 1212120.00 | 1.0000 | 0.00 |
| 16 | 4 | operation_dag_track_tasks | 0.20380000 | 78508.30 | 0.0643 | 1455.73 |
| 16 | 4 | ready_queue_track_tasks | 0.25290000 | 63266.10 | 0.0518 | 1830.53 |
| 16 | 4 | sequential | 0.01310000 | 1221370.00 | 1.0000 | 0.00 |
| 16 | 8 | operation_dag_track_tasks | 0.42920000 | 37278.70 | 0.0310 | 3127.07 |
| 16 | 8 | ready_queue_track_tasks | 0.38580000 | 41472.30 | 0.0345 | 2800.75 |
| 16 | 8 | sequential | 0.01330000 | 1203010.00 | 1.0000 | 0.00 |
| 32 | 0 | operation_dag_track_tasks | 0.39620000 | 80767.30 | 0.0674 | 1383.90 |
| 32 | 0 | ready_queue_track_tasks | 0.38090000 | 84011.60 | 0.0701 | 1326.59 |
| 32 | 0 | sequential | 0.02670000 | 1198500.00 | 1.0000 | 0.00 |
| 32 | 1 | operation_dag_track_tasks | 0.14440000 | 221607.00 | 0.1807 | 453.26 |
| 32 | 1 | ready_queue_track_tasks | 0.11750000 | 272340.00 | 0.2221 | 350.19 |
| 32 | 1 | sequential | 0.02610000 | 1226050.00 | 1.0000 | 0.00 |
| 32 | 2 | operation_dag_track_tasks | 0.16200000 | 197531.00 | 0.1611 | 520.69 |
| 32 | 2 | ready_queue_track_tasks | 0.15020000 | 213049.00 | 0.1738 | 475.48 |
| 32 | 2 | sequential | 0.02610000 | 1226050.00 | 1.0000 | 0.00 |
| 32 | 4 | operation_dag_track_tasks | 0.25210000 | 126934.00 | 0.1039 | 862.21 |
| 32 | 4 | ready_queue_track_tasks | 0.25700000 | 124514.00 | 0.1019 | 880.92 |
| 32 | 4 | sequential | 0.02620000 | 1221370.00 | 1.0000 | 0.00 |
| 32 | 8 | operation_dag_track_tasks | 0.37720000 | 84835.60 | 0.0710 | 1307.46 |
| 32 | 8 | ready_queue_track_tasks | 0.39890000 | 80220.60 | 0.0672 | 1388.43 |
| 32 | 8 | sequential | 0.02680000 | 1194030.00 | 1.0000 | 0.00 |
| 64 | 0 | operation_dag_track_tasks | 0.42400000 | 150943.00 | 0.1233 | 710.71 |
| 64 | 0 | ready_queue_track_tasks | 0.40120000 | 159521.00 | 0.1304 | 667.11 |
| 64 | 0 | sequential | 0.05230000 | 1223710.00 | 1.0000 | 0.00 |
| 64 | 1 | operation_dag_track_tasks | 0.15800000 | 405063.00 | 0.3278 | 205.02 |
| 64 | 1 | ready_queue_track_tasks | 0.15450000 | 414239.00 | 0.3353 | 198.26 |
| 64 | 1 | sequential | 0.05180000 | 1235520.00 | 1.0000 | 0.00 |
| 64 | 2 | operation_dag_track_tasks | 0.18290000 | 349918.00 | 0.2854 | 250.38 |
| 64 | 2 | ready_queue_track_tasks | 0.17110000 | 374050.00 | 0.3051 | 227.78 |
| 64 | 2 | sequential | 0.05220000 | 1226050.00 | 1.0000 | 0.00 |
| 64 | 4 | operation_dag_track_tasks | 0.28360000 | 225670.00 | 0.1823 | 448.55 |
| 64 | 4 | ready_queue_track_tasks | 0.22430000 | 285332.00 | 0.2305 | 333.85 |
| 64 | 4 | sequential | 0.05170000 | 1237910.00 | 1.0000 | 0.00 |
| 64 | 8 | operation_dag_track_tasks | 0.40750000 | 157055.00 | 0.1863 | 436.89 |
| 64 | 8 | ready_queue_track_tasks | 0.38720000 | 165289.00 | 0.1960 | 410.14 |
| 64 | 8 | sequential | 0.07590000 | 843215.00 | 1.0000 | 0.00 |
| 128 | 0 | operation_dag_track_tasks | 0.43540000 | 293983.00 | 0.2441 | 309.60 |
| 128 | 0 | ready_queue_track_tasks | 0.44890000 | 285141.00 | 0.2368 | 322.30 |
| 128 | 0 | sequential | 0.10630000 | 1204140.00 | 1.0000 | 0.00 |
| 128 | 1 | operation_dag_track_tasks | 0.25080000 | 510367.00 | 0.4215 | 137.28 |
| 128 | 1 | ready_queue_track_tasks | 0.22680000 | 564374.00 | 0.4660 | 114.57 |
| 128 | 1 | sequential | 0.10570000 | 1210970.00 | 1.0000 | 0.00 |
| 128 | 2 | operation_dag_track_tasks | 0.24750000 | 517172.00 | 0.4271 | 134.15 |
| 128 | 2 | ready_queue_track_tasks | 0.22230000 | 575798.00 | 0.4755 | 110.31 |
| 128 | 2 | sequential | 0.10570000 | 1210970.00 | 1.0000 | 0.00 |
| 128 | 4 | operation_dag_track_tasks | 0.26870000 | 476368.00 | 0.5348 | 86.99 |
| 128 | 4 | ready_queue_track_tasks | 0.26970000 | 474601.00 | 0.5328 | 87.68 |
| 128 | 4 | sequential | 0.14370000 | 890745.00 | 1.0000 | 0.00 |
| 128 | 8 | operation_dag_track_tasks | 0.43630000 | 293376.00 | 0.2425 | 312.38 |
| 128 | 8 | ready_queue_track_tasks | 0.45990000 | 278321.00 | 0.2301 | 334.69 |
| 128 | 8 | sequential | 0.10580000 | 1209830.00 | 1.0000 | 0.00 |
| 256 | 0 | operation_dag_track_tasks | 0.49110000 | 521279.00 | 0.4280 | 133.63 |
| 256 | 0 | ready_queue_track_tasks | 0.47600000 | 537815.00 | 0.4416 | 126.45 |
| 256 | 0 | sequential | 0.21020000 | 1217890.00 | 1.0000 | 0.00 |
| 256 | 1 | operation_dag_track_tasks | 0.42880000 | 597015.00 | 0.4862 | 105.66 |
| 256 | 1 | ready_queue_track_tasks | 0.47890000 | 534558.00 | 0.4354 | 129.69 |
| 256 | 1 | sequential | 0.20850000 | 1227820.00 | 1.0000 | 0.00 |
| 256 | 2 | operation_dag_track_tasks | 0.44720000 | 572451.00 | 0.4636 | 115.73 |
| 256 | 2 | ready_queue_track_tasks | 0.32690000 | 783114.00 | 0.6341 | 57.69 |
| 256 | 2 | sequential | 0.20730000 | 1234930.00 | 1.0000 | 0.00 |
| 256 | 4 | operation_dag_track_tasks | 0.45720000 | 559930.00 | 0.4547 | 119.91 |
| 256 | 4 | ready_queue_track_tasks | 0.35330000 | 724597.00 | 0.5885 | 69.94 |
| 256 | 4 | sequential | 0.20790000 | 1231360.00 | 1.0000 | 0.00 |
| 256 | 8 | operation_dag_track_tasks | 0.49960000 | 512410.00 | 0.4189 | 138.70 |
| 256 | 8 | ready_queue_track_tasks | 0.46390000 | 551843.00 | 0.4512 | 121.64 |
| 256 | 8 | sequential | 0.20930000 | 1223120.00 | 1.0000 | 0.00 |

## Interpretation

- Speedup above 1.0 means faster than sequential execution.
- Speedup below 1.0 means slower than sequential execution.
- Scheduler overhead includes task creation and synchronization.
- Worker count alone does not guarantee acceleration.

## Limitations

- CPU scheduler experiment only.
- No GPU execution measured.
- No energy or battery measurements.
- No CPU/GPU crossover established.
- Results depend on hardware, compiler and workload.

## Reproducibility

Original raw CSV measurements are retained separately.
This report is generated from the aggregate CSV.
No benchmark rerun is required for this analysis.

