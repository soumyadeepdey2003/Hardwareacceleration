#include "ekf/original/gpu/ekf_original_gpu_stages.cuh"

namespace kf::ekf::original::gpu_detail {

__device__ bool original_ekf_gpu_stage_08_state_correction(
    OriginalEkfGpuWorkspace* w) noexcept
{
    if (!w)
        return false;

    for (int i = 0; i < 6; ++i) {
        double corr = 0.0;
        for (int j = 0; j < 3; ++j)
            corr += w->K[i * 3 + j] * w->innovation[j];

        const double updated = w->predicted_x[i] + corr;
        if (!gpu_finite(updated))
            return false;
        w->corrected_x[i] = updated;
    }

    return true;
}

} // namespace kf::ekf::original::gpu_detail
