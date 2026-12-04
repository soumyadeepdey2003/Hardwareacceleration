#include "lkf/original/gpu/lkf_original_gpu_stages.cuh"

namespace kf::lkf::gpu_detail {

__device__ bool original_lkf_gpu_stage_05_kalman_gain(
    OriginalLkfGpuWorkspace* w) noexcept
{
    if (w == nullptr) {
        return false;
    }

    const double a = w->S[0];
    const double b = w->S[1];
    const double c = w->S[2];

    const double d = w->S[3];
    const double e = w->S[4];
    const double f = w->S[5];

    const double g = w->S[6];
    const double h = w->S[7];
    const double t = w->S[8];

    const double determinant =
        a * (e * t - f * h)
        - b * (d * t - f * g)
        + c * (d * h - e * g);

    if (!gpu_finite(determinant) ||
        determinant == 0.0) {
        return false;
    }

    const double reciprocal = 1.0 / determinant;

    if (!gpu_finite(reciprocal)) {
        return false;
    }

    // Conventional adjugate/determinant inverse.
    w->inverse_S[0] = (e * t - f * h) * reciprocal;
    w->inverse_S[1] = (c * h - b * t) * reciprocal;
    w->inverse_S[2] = (b * f - c * e) * reciprocal;

    w->inverse_S[3] = (f * g - d * t) * reciprocal;
    w->inverse_S[4] = (a * t - c * g) * reciprocal;
    w->inverse_S[5] = (c * d - a * f) * reciprocal;

    w->inverse_S[6] = (d * h - e * g) * reciprocal;
    w->inverse_S[7] = (b * g - a * h) * reciprocal;
    w->inverse_S[8] = (a * e - b * d) * reciprocal;

    for (int i = 0; i < 9; ++i) {
        if (!gpu_finite(w->inverse_S[i])) {
            return false;
        }
    }

    // K = P_pred * H^T * inverse(S).
    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 3; ++c) {
            double sum = 0.0;

            for (int k = 0; k < 3; ++k) {
                sum += w->predicted_P[r * 6 + k] *
                       w->inverse_S[k * 3 + c];
            }

            w->K[r * 3 + c] = sum;

            if (!gpu_finite(sum)) {
                return false;
            }
        }
    }

    return true;
}

} // namespace kf::lkf::gpu_detail
