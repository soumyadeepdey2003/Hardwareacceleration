#include "ekf/original/gpu/ekf_original_gpu_stages.cuh"

namespace kf::ekf::original::gpu_detail {

__device__ bool original_ekf_gpu_stage_07_kalman_gain(
    OriginalEkfGpuWorkspace* w) noexcept
{
    if (!w)
        return false;

    double aug[3][6]{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c)
            aug[r][c] = w->S[r * 3 + c];
        aug[r][r + 3] = 1.0;
    }

    for (int p = 0; p < 3; ++p) {
        int pivot_row = p;
        double largest = fabs(aug[p][p]);

        for (int r = p + 1; r < 3; ++r) {
            const double cand = fabs(aug[r][p]);
            if (cand > largest) {
                largest = cand;
                pivot_row = r;
            }
        }

        if (!gpu_finite(largest) || largest <= 1.0e-14)
            return false;

        if (pivot_row != p) {
            for (int c = 0; c < 6; ++c) {
                const double tmp = aug[p][c];
                aug[p][c] = aug[pivot_row][c];
                aug[pivot_row][c] = tmp;
            }
        }

        const double div = aug[p][p];
        for (int c = 0; c < 6; ++c)
            aug[p][c] /= div;

        for (int r = 0; r < 3; ++r) {
            if (r == p)
                continue;
            const double factor = aug[r][p];
            for (int c = 0; c < 6; ++c)
                aug[r][c] -= factor * aug[p][c];
        }
    }

    double invS[9]{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            invS[r * 3 + c] = aug[r][c + 3];
            if (!gpu_finite(invS[r * 3 + c]))
                return false;
        }
    }

    double pht[18]{};
    for (int i = 0; i < 6; ++i) {
        for (int m = 0; m < 3; ++m) {
            double sum = 0.0;
            for (int j = 0; j < 3; ++j) {
                const double p_ij = (i < 3)
                    ? w->predicted_A[i * 3 + j]
                    : w->predicted_C[j * 3 + (i - 3)];
                sum += p_ij * w->H[m * 6 + j];
            }
            pht[i * 3 + m] = sum;
        }
    }

    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 3; ++j) {
            double sum = 0.0;
            for (int k = 0; k < 3; ++k)
                sum += pht[i * 3 + k] * invS[k * 3 + j];
            if (!gpu_finite(sum))
                return false;
            w->K[i * 3 + j] = sum;
        }
    }

    return true;
}

} // namespace kf::ekf::original::gpu_detail
