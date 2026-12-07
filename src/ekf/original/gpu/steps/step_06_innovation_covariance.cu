#include "ekf/original/gpu/ekf_original_gpu_stages.cuh"

namespace kf::ekf::original::gpu_detail {

__device__ bool original_ekf_gpu_stage_06_innovation_covariance(
    OriginalEkfGpuWorkspace* w) noexcept
{
    if (!w || w->measurement_valid == 0)
        return false;

    double S[9]{};

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double val = w->measurement_R[r * 3 + c];
            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3; ++j) {
                    val += w->H[r * 6 + i] *
                           w->predicted_A[i * 3 + j] *
                           w->H[c * 6 + j];
                }
            }
            if (!gpu_finite(val))
                return false;
            S[r * 3 + c] = val;
        }
    }

    for (int r = 0; r < 3; ++r) {
        for (int c = r + 1; c < 3; ++c) {
            const double sym = 0.5 * (S[r * 3 + c] + S[c * 3 + r]);
            S[r * 3 + c] = sym;
            S[c * 3 + r] = sym;
        }
    }

    for (int i = 0; i < 9; ++i)
        w->S[i] = S[i];

    return true;
}

} // namespace kf::ekf::original::gpu_detail
