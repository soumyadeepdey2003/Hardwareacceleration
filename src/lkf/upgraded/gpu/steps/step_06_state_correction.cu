#include "lkf/upgraded/gpu/lkf_upgraded_gpu_stages.cuh"

namespace kf::lkf::upgraded::gpu_detail {

__device__ bool upgraded_lkf_gpu_stage_06_state_correction(
    UpgradedLkfGpuWorkspace* w) noexcept
{
    if (!w)
        return false;

    for (int r = 0; r < 6; ++r) {
        double corr = 0.0;
        for (int c = 0; c < 3; ++c)
            corr += w->K[3 * r + c] * w->innovation[c];
        const double val = w->predicted_x[r] + corr;
        if (!gpu_finite(val))
            return false;
        w->corrected_x[r] = val;
    }
    return true;
}

} // namespace kf::lkf::upgraded::gpu_detail
