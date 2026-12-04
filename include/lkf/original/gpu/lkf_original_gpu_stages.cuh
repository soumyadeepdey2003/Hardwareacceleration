#pragma once

#ifndef __CUDACC__
#error "This interface must be compiled by NVCC."
#endif

#include <math.h>

namespace kf::lkf::gpu_detail {

struct OriginalLkfGpuWorkspace {
    double input_x[6]{};
    double input_P[36]{};
    double measurement_z[3]{};
    double measurement_R[9]{};

    double predicted_x[6]{};
    double predicted_P[36]{};

    double innovation[3]{};
    double S[9]{};
    double inverse_S[9]{};
    double K[18]{};

    double corrected_x[6]{};

    double joseph_transform[36]{};
    double joseph_left[36]{};
    double corrected_P[36]{};

    double dt = 0.0;
    double acceleration_variance = 0.0;

    int measurement_valid = 0;
};

__device__ __forceinline__
bool gpu_finite(double value) noexcept {
    return isfinite(value) != 0;
}

__device__ bool original_lkf_gpu_stage_01_state_prediction(
    OriginalLkfGpuWorkspace* w) noexcept;

__device__ bool original_lkf_gpu_stage_02_covariance_prediction(
    OriginalLkfGpuWorkspace* w) noexcept;

__device__ bool original_lkf_gpu_stage_03_innovation_calculation(
    OriginalLkfGpuWorkspace* w) noexcept;

__device__ bool original_lkf_gpu_stage_04_innovation_covariance(
    OriginalLkfGpuWorkspace* w) noexcept;

__device__ bool original_lkf_gpu_stage_05_kalman_gain(
    OriginalLkfGpuWorkspace* w) noexcept;

__device__ bool original_lkf_gpu_stage_06_state_correction(
    OriginalLkfGpuWorkspace* w) noexcept;

__device__ bool original_lkf_gpu_stage_07_joseph_covariance_correction(
    OriginalLkfGpuWorkspace* w) noexcept;

} // namespace kf::lkf::gpu_detail
