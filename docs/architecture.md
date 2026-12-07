# System Architecture & Algorithmic Specification

## 1. State & Covariance Representation
- **State Vector ($6 \times 1$):** $x = [p_x, p_y, p_z, v_x, v_y, v_z]^T$ in 3D Cartesian coordinates.
- **Block Covariance ($6 \times 6$):** Partitioned into four $3 \times 3$ blocks:
  $$P = \begin{bmatrix} A & C \\ C^T & D \end{bmatrix}$$
  where $A$ is position covariance, $C$ is position-velocity cross-covariance, and $D$ is velocity covariance.

## 2. Execution Backends
1. **CPU Sequential:** Single-threaded cache-local baseline.
2. **CPU OpenMP Parallel:** Static/dynamic parallel track batching across hardware threads.
3. **CUDA GPU:** Per-track device kernels (`*.cu`) with separated device stages and host-device batch orchestration.
4. **Adaptive Runtime Dispatcher:** Uses empirical batch crossover thresholds (`cpu_parallel_crossover_batch`, `gpu_end_to_end_crossover_batch`) from `kf::calibration::run_calibration_suite` to select the lowest-latency backend per batch size.
