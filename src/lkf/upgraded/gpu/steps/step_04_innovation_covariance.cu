#include "lkf/upgraded/gpu/lkf_upgraded_gpu_stages.cuh"

namespace kf::lkf::upgraded::gpu_detail {

__device__ bool upgraded_lkf_gpu_stage_04_innovation_covariance(
    UpgradedLkfGpuWorkspace* w) noexcept
{
    if (!w)
        return false;

    for (int i = 0; i < 9; ++i) {
        if (!gpu_finite(w->measurement_R[i]))
            return false;
        w->S[i] = w->predicted_A[i] + w->measurement_R[i];
        if (!gpu_finite(w->S[i]))
            return false;
    }
    return true;
}

} // namespace kf::lkf::upgraded::gpu_detail
