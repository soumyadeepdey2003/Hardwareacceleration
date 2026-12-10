# Hardware Calibration & Crossover Report

- **CPU Hardware Threads:** 12
- **OpenMP Max Threads:** 12
- **CUDA Available:** Yes
- **GPU Device:** NVIDIA GeForce RTX 2060 (30 SMs)

## Crossover Summary

| Filter | CPU Parallel Crossover | GPU Kernel Crossover | GPU End-to-End Crossover | Recommendation |
|---|---:|---:|---:|---|
| LKF Original | 64 | 512 | 0 | adaptive |
| LKF Upgraded | 64 | 2048 | 0 | adaptive |
| EKF Original | 32 | 1024 | 32768 | adaptive |
| EKF Upgraded | 32 | 256 | 32768 | adaptive |

## Batch Timing Table (ms)

| Filter | Batch | CPU Seq | CPU Parallel | GPU Kernel | GPU E2E |
|---|---:|---:|---:|---:|---:|
| LKF Original | 32 | 0.0122 | 0.0634 | 0.2215 | 23.7741 |
| LKF Original | 64 | 0.0291 | 0.0067 | 0.0681 | 0.2262 |
| LKF Original | 128 | 0.0592 | 0.0088 | 0.1137 | 0.2803 |
| LKF Original | 256 | 0.1283 | 0.0158 | 0.1140 | 0.3213 |
| LKF Original | 512 | 0.2345 | 0.3520 | 0.1130 | 0.3525 |
| LKF Original | 1024 | 0.4690 | 0.0775 | 0.1124 | 0.4425 |
| LKF Original | 2048 | 0.9379 | 0.1091 | 0.1296 | 0.6274 |
| LKF Original | 4096 | 1.7229 | 0.2423 | 0.2247 | 1.2032 |
| LKF Original | 8192 | 3.3070 | 0.4848 | 0.3613 | 2.5631 |
| LKF Original | 16384 | 6.3724 | 0.9501 | 0.5993 | 4.3940 |
| LKF Original | 32768 | 12.9703 | 2.5640 | 1.0514 | 9.1757 |
| LKF Upgraded | 32 | 0.0060 | 0.0239 | 0.0571 | 0.2170 |
| LKF Upgraded | 64 | 0.0144 | 0.0053 | 0.0353 | 0.1888 |
| LKF Upgraded | 128 | 0.0288 | 0.0085 | 0.0557 | 0.2179 |
| LKF Upgraded | 256 | 0.0574 | 0.0157 | 0.0554 | 0.2315 |
| LKF Upgraded | 512 | 0.1162 | 0.0284 | 0.0538 | 0.2667 |
| LKF Upgraded | 1024 | 0.2315 | 0.0539 | 0.0544 | 0.3362 |
| LKF Upgraded | 2048 | 0.4639 | 0.1114 | 0.0645 | 0.4676 |
| LKF Upgraded | 4096 | 0.9274 | 0.2995 | 0.1076 | 0.8737 |
| LKF Upgraded | 8192 | 1.6575 | 0.5425 | 0.1950 | 1.5641 |
| LKF Upgraded | 16384 | 3.1806 | 1.3772 | 0.3500 | 2.8390 |
| LKF Upgraded | 32768 | 6.4973 | 3.7039 | 0.6011 | 5.2477 |
| EKF Original | 32 | 0.0178 | 0.0055 | 0.0804 | 0.2296 |
| EKF Original | 64 | 0.0358 | 0.0082 | 0.0729 | 0.2083 |
| EKF Original | 128 | 0.0715 | 0.0174 | 0.0878 | 0.2508 |
| EKF Original | 256 | 0.1438 | 0.0287 | 0.0942 | 0.2691 |
| EKF Original | 512 | 0.2871 | 0.0638 | 0.1047 | 0.2992 |
| EKF Original | 1024 | 0.5745 | 0.1362 | 0.1261 | 0.3602 |
| EKF Original | 2048 | 1.1495 | 0.2089 | 0.1687 | 0.4819 |
| EKF Original | 4096 | 2.0123 | 0.4706 | 0.3128 | 0.8936 |
| EKF Original | 8192 | 3.8283 | 0.9962 | 0.5407 | 1.5449 |
| EKF Original | 16384 | 7.8919 | 2.1587 | 0.9775 | 2.7930 |
| EKF Original | 32768 | 15.5456 | 5.2049 | 1.8094 | 5.1697 |
| EKF Upgraded | 32 | 0.0136 | 0.0044 | 0.0732 | 0.2301 |
| EKF Upgraded | 64 | 0.0272 | 0.0147 | 0.0460 | 0.1987 |
| EKF Upgraded | 128 | 0.0545 | 0.0124 | 0.0715 | 0.2586 |
| EKF Upgraded | 256 | 0.1101 | 0.1096 | 0.0722 | 0.2516 |
| EKF Upgraded | 512 | 0.2198 | 0.0410 | 0.0704 | 0.2805 |
| EKF Upgraded | 1024 | 0.4384 | 0.0793 | 0.0710 | 0.3543 |
| EKF Upgraded | 2048 | 0.8778 | 0.1619 | 0.0807 | 0.4944 |
| EKF Upgraded | 4096 | 1.5054 | 0.3095 | 0.1355 | 0.8930 |
| EKF Upgraded | 8192 | 2.8507 | 0.7482 | 0.2328 | 1.5998 |
| EKF Upgraded | 16384 | 5.7251 | 1.6132 | 0.3891 | 2.9924 |
| EKF Upgraded | 32768 | 11.5030 | 8.1642 | 0.6744 | 5.7844 |
