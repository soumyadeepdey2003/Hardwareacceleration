#pragma once

#ifndef __CUDACC__
#error "This interface must be compiled by NVCC."
#endif

#include <math.h>

namespace kf::lkf::upgraded::gpu_detail {

struct UpgradedLkfGpuWorkspace {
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

    double innovation[3]{};
    double S[9]{};
    double K[18]{};

    double corrected_x[6]{};
    double corrected_A[9]{};
    double corrected_C[9]{};
    double corrected_D[9]{};

    double dt = 0.0;
    double acceleration_noise_std = 0.0;
};

__device__ __forceinline__
bool gpu_finite(double value) noexcept {
    return isfinite(value) != 0;
}

__device__ bool upgraded_lkf_gpu_stage_01_state_prediction(
    UpgradedLkfGpuWorkspace* w) noexcept;

__device__ bool upgraded_lkf_gpu_stage_02_covariance_prediction(
    UpgradedLkfGpuWorkspace* w) noexcept;

__device__ bool upgraded_lkf_gpu_stage_03_innovation_calculation(
    UpgradedLkfGpuWorkspace* w) noexcept;

__device__ bool upgraded_lkf_gpu_stage_04_innovation_covariance(
    UpgradedLkfGpuWorkspace* w) noexcept;

__device__ bool upgraded_lkf_gpu_stage_05_kalman_gain(
    UpgradedLkfGpuWorkspace* w) noexcept;

__device__ bool upgraded_lkf_gpu_stage_06_state_correction(
    UpgradedLkfGpuWorkspace* w) noexcept;

__device__ bool upgraded_lkf_gpu_stage_07_joseph_covariance_correction(
    UpgradedLkfGpuWorkspace* w) noexcept;

} // namespace kf::lkf::upgraded::gpu_detail
