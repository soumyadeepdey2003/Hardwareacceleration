# LKF--EKF: Multi-Backend Accelerated 3D Object Tracking Framework

A C++17 / OpenMP / CUDA multi-target tracking framework comparing **Original** and **Upgraded (Block-Structured)** implementations of the **Linear Kalman Filter (LKF)** and **Extended Kalman Filter (EKF)** across CPU Sequential, CPU OpenMP Parallel, CUDA GPU, and Hardware-Calibrated Adaptive Dispatch backends.

## Architecture Overview

- **7-Step Linear Kalman Filter (`include/lkf/`, `src/lkf/`)**:
  1. State Prediction ($\hat{x}_{k|k-1} = F \hat{x}_{k-1|k-1}$)
  2. Covariance Prediction ($P_{k|k-1} = F P_{k-1|k-1} F^T + Q$)
  3. Innovation Calculation ($y_k = z_k - H \hat{x}_{k|k-1}$)
  4. Innovation Covariance ($S_k = H P_{k|k-1} H^T + R$)
  5. Kalman Gain ($K_k = P_{k|k-1} H^T S_k^{-1}$)
  6. State Correction ($\hat{x}_{k|k} = \hat{x}_{k|k-1} + K_k y_k$)
  7. Joseph-Form Covariance Correction ($P_{k|k} = (I - K_k H) P_{k|k-1} (I - K_k H)^T + K_k R K_k^T$)
- **10-Step Spherical-to-Cartesian EKF (`include/ekf/`, `src/ekf/`)**:
  Adds nonlinear range/azimuth/elevation measurement prediction $h(\hat{x}_{k|k-1})$, analytical $3 \times 6$ measurement Jacobian $H_k$, angle wrapping, and spherical-to-Cartesian new-track initialization.
- **Upgraded Block-Structured Formulation**:
  Exploits the $3 \times 3$ block structure $(A, C, D)$ of the $6 \times 6$ covariance matrix and exact $3 \times 3$ analytical/Cramer/Cholesky solvers while preserving numerical equivalence ($< 10^{-11}$) with the Original formulation.
- **Adaptive Hardware Scheduler (`include/calibration/`, `src/calibration/`, `include/adaptive/`, `src/adaptive/`)**:
  Profiles CPU hardware threads, OpenMP scaling, and CUDA end-to-end PCIe + kernel latency to route batch workloads dynamically to the optimal backend.
- **Detection-to-Tracking Pipeline (`detection/`)**:
  End-to-end `VideoReader` $\rightarrow$ `ObjectDetector` $\rightarrow$ `MeasurementConverter` $\rightarrow$ `MeasurementExporter` integration.

## Repository Layout

- `include/` & `src/`: Core LKF, EKF, common math/DAG/scheduler, calibration, and adaptive execution libraries.
- `apps/`: 14 standalone executables covering all LKF/EKF Original & Upgraded backends plus `lkf_adaptive` and `ekf_adaptive`.
- `detection/`: Front-end frame reader, detector, Cartesian/spherical measurement converter, and CSV exporter.
- `benchmarks/`: Calibration, PCIe transfer, crossover analysis, DAG/scheduler, and full comparison benchmarks.
- `tests/`: Numerical equivalence, detection pipeline, adaptive dispatcher, and 3D trajectory RMSE verification suites.
- `scripts/`: Build, validation, dataset preparation, and result analysis scripts.
