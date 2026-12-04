#include "lkf/original/gpu/lkf_original_gpu_stages.cuh"

namespace kf::lkf::gpu_detail {

__device__ bool original_lkf_gpu_stage_07_joseph_covariance_correction(
    OriginalLkfGpuWorkspace* w) noexcept
{
    if (w == nullptr) {
        return false;
    }

    // G = I - K*H, H = [I3 0].
    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            const double kh =
                (c < 3) ? w->K[r * 3 + c] : 0.0;

            w->joseph_transform[r * 6 + c] =
                (r == c ? 1.0 : 0.0) - kh;
        }
    }

    // Intermediate = G * P_pred.
    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            double sum = 0.0;

            for (int k = 0; k < 6; ++k) {
                sum +=
                    w->joseph_transform[r * 6 + k] *
                    w->predicted_P[k * 6 + c];
            }

            w->joseph_left[r * 6 + c] = sum;
        }
    }

    // First Joseph term: G * P_pred * G^T.
    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            double sum = 0.0;

            for (int k = 0; k < 6; ++k) {
                sum +=
                    w->joseph_left[r * 6 + k] *
                    w->joseph_transform[c * 6 + k];
            }

            w->corrected_P[r * 6 + c] = sum;
        }
    }

    // Second Joseph term: K * R * K^T.
    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            double sum = 0.0;

            for (int k = 0; k < 3; ++k) {
                for (int m = 0; m < 3; ++m) {
                    sum +=
                        w->K[r * 3 + k] *
                        w->measurement_R[k * 3 + m] *
                        w->K[c * 3 + m];
                }
            }

            w->corrected_P[r * 6 + c] += sum;
        }
    }

    for (int i = 0; i < 36; ++i) {
        if (!gpu_finite(w->corrected_P[i])) {
            return false;
        }
    }

    return true;
}

} // namespace kf::lkf::gpu_detail
