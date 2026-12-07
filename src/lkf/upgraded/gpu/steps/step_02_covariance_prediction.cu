#include "lkf/upgraded/gpu/lkf_upgraded_gpu_stages.cuh"

namespace kf::lkf::upgraded::gpu_detail {

__device__ bool upgraded_lkf_gpu_stage_02_covariance_prediction(
    UpgradedLkfGpuWorkspace* w) noexcept
{
    if (!w || !gpu_finite(w->dt) || w->dt < 0.0 ||
        !gpu_finite(w->acceleration_noise_std) || w->acceleration_noise_std < 0.0)
        return false;

    const double dt = w->dt;
    const double t2 = dt * dt;
    const double t3 = t2 * dt;
    const double t4 = t2 * t2;
    const double q = w->acceleration_noise_std * w->acceleration_noise_std;

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            const int n = 3 * r + c;
            w->predicted_A[n] = w->input_A[n] + dt * (w->input_C[n] + w->input_C[3 * c + r]) + t2 * w->input_D[n];
            w->predicted_C[n] = w->input_C[n] + dt * w->input_D[n];
            w->predicted_D[n] = w->input_D[n];
        }
    }

    const double qpp = q * t4 * 0.25;
    const double qpv = q * t3 * 0.5;
    const double qvv = q * t2;
    for (int i = 0; i < 3; ++i) {
        w->predicted_A[3 * i + i] += qpp;
        w->predicted_C[3 * i + i] += qpv;
        w->predicted_D[3 * i + i] += qvv;
    }

    for (int i = 0; i < 9; ++i) {
        if (!gpu_finite(w->predicted_A[i]) || !gpu_finite(w->predicted_C[i]) || !gpu_finite(w->predicted_D[i]))
            return false;
    }
    return true;
}

} // namespace kf::lkf::upgraded::gpu_detail
