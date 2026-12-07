#include "lkf/upgraded/gpu/lkf_upgraded_gpu_stages.cuh"

namespace kf::lkf::upgraded::gpu_detail {

__device__ bool upgraded_lkf_gpu_stage_03_innovation_calculation(
    UpgradedLkfGpuWorkspace* w) noexcept
{
    if (!w)
        return false;

    for (int i = 0; i < 3; ++i) {
        if (!gpu_finite(w->measurement_z[i]) || !gpu_finite(w->predicted_x[i]))
            return false;
        w->innovation[i] = w->measurement_z[i] - w->predicted_x[i];
        if (!gpu_finite(w->innovation[i]))
            return false;
    }
    return true;
}

} // namespace kf::lkf::upgraded::gpu_detail
