#include "lkf/original/gpu/lkf_original_gpu_stages.cuh"

namespace kf::lkf::gpu_detail {

__device__ bool original_lkf_gpu_stage_04_innovation_covariance(
    OriginalLkfGpuWorkspace* w) noexcept
{
    if (w == nullptr) {
        return false;
    }

    for (int i = 0; i < 9; ++i) {
        if (!gpu_finite(w->measurement_R[i])) {
            return false;
        }
    }

    // H = [I3 0].
    // S = H * P_pred * H^T + R.
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            const int index = r * 3 + c;

            w->S[index] =
                w->predicted_P[r * 6 + c] +
                w->measurement_R[index];

            if (!gpu_finite(w->S[index])) {
                return false;
            }
        }
    }

    return true;
}

} // namespace kf::lkf::gpu_detail
