#include "lkf/original/gpu/lkf_original_gpu_stages.cuh"

namespace kf::lkf::gpu_detail {

__device__ bool original_lkf_gpu_stage_06_state_correction(
    OriginalLkfGpuWorkspace* w) noexcept
{
    if (w == nullptr) {
        return false;
    }

    for (int r = 0; r < 6; ++r) {
        double correction = 0.0;

        for (int c = 0; c < 3; ++c) {
            correction +=
                w->K[r * 3 + c] *
                w->innovation[c];
        }

        w->corrected_x[r] =
            w->predicted_x[r] + correction;

        if (!gpu_finite(w->corrected_x[r])) {
            return false;
        }
    }

    return true;
}

} // namespace kf::lkf::gpu_detail
