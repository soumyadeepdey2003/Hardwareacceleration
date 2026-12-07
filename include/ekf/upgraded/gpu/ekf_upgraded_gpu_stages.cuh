#pragma once

#ifndef __CUDACC__
#error "This interface must be compiled by NVCC."
#endif

#include <math.h>

namespace kf::ekf::upgraded::gpu_detail {

struct UpgradedEkfGpuWorkspace {
    double input_x[6]{};
    double input_A[9]{};
    double input_C[9]{};
    double input_D[9]{};

    double measurement_z[3]{};
    double measurement_R[9]{};

    double predicted_x[6]{};
    double predicted_A[9]{};
    double predicted_C[9]{};
    double predicted_D[9]{};

    double qxy = 0.0;
    double rxy = 0.0;
    double range = 0.0;

    double predicted_z[3]{};
    double H[18]{};
    double innovation[3]{};
    double S[9]{};
    double K[18]{};

    double corrected_x[6]{};
    double corrected_A[9]{};
    double corrected_C[9]{};
    double corrected_D[9]{};

    double dt = 0.0;
    double acceleration_noise_std = 0.0;
    int measurement_valid = 0;
};

__device__ __forceinline__ bool gpu_finite(double v) noexcept { return isfinite(v) != 0; }

__device__ bool upgraded_ekf_gpu_stage_01_state_prediction(UpgradedEkfGpuWorkspace* w) noexcept;
__device__ bool upgraded_ekf_gpu_stage_02_covariance_prediction(UpgradedEkfGpuWorkspace* w) noexcept;
__device__ bool upgraded_ekf_gpu_stage_03_measurement_prediction(UpgradedEkfGpuWorkspace* w) noexcept;
__device__ bool upgraded_ekf_gpu_stage_04_measurement_jacobian(UpgradedEkfGpuWorkspace* w) noexcept;
__device__ bool upgraded_ekf_gpu_stage_05_innovation_calculation(UpgradedEkfGpuWorkspace* w) noexcept;
__device__ bool upgraded_ekf_gpu_stage_06_innovation_covariance(UpgradedEkfGpuWorkspace* w) noexcept;
__device__ bool upgraded_ekf_gpu_stage_07_kalman_gain(UpgradedEkfGpuWorkspace* w) noexcept;
__device__ bool upgraded_ekf_gpu_stage_08_state_correction(UpgradedEkfGpuWorkspace* w) noexcept;
__device__ bool upgraded_ekf_gpu_stage_09_joseph_covariance_correction(UpgradedEkfGpuWorkspace* w) noexcept;
__device__ bool upgraded_ekf_gpu_stage_10_new_track_initialization(
    const double measurement_z[3], int measurement_valid,
    const double initial_A[9], const double initial_C[9], const double initial_D[9],
    double out_x[6], double out_A[9], double out_C[9], double out_D[9]) noexcept;

} // namespace kf::ekf::upgraded::gpu_detail
