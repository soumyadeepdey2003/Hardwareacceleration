#include "ekf/original/gpu/ekf_original_gpu_stages.cuh"

namespace kf::ekf::original::gpu_detail {

__device__ bool original_ekf_gpu_stage_09_joseph_covariance_correction(
    OriginalEkfGpuWorkspace* w) noexcept
{
    if (!w || w->measurement_valid == 0)
        return false;

    double P[36]{};
    double M[36]{};
    double MP[36]{};
    double joseph_left[36]{};
    double KR[18]{};
    double result[36]{};

    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            if (r < 3 && c < 3)
                P[r * 6 + c] = w->predicted_A[r * 3 + c];
            else if (r < 3 && c >= 3)
                P[r * 6 + c] = w->predicted_C[r * 3 + (c - 3)];
            else if (r >= 3 && c < 3)
                P[r * 6 + c] = w->predicted_C[c * 3 + (r - 3)];
            else
                P[r * 6 + c] = w->predicted_D[(r - 3) * 3 + (c - 3)];
        }
    }

    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            double val = (r == c) ? 1.0 : 0.0;
            for (int k = 0; k < 3; ++k)
                val -= w->K[r * 3 + k] * w->H[k * 6 + c];
            M[r * 6 + c] = val;
        }
    }

    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            double val = 0.0;
            for (int k = 0; k < 6; ++k)
                val += M[r * 6 + k] * P[k * 6 + c];
            MP[r * 6 + c] = val;
        }
    }

    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            double val = 0.0;
            for (int k = 0; k < 6; ++k)
                val += MP[r * 6 + k] * M[c * 6 + k];
            joseph_left[r * 6 + c] = val;
        }
    }

    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 3; ++c) {
            double val = 0.0;
            for (int k = 0; k < 3; ++k)
                val += w->K[r * 3 + k] * w->measurement_R[k * 3 + c];
            KR[r * 3 + c] = val;
        }
    }

    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            double val = 0.0;
            for (int k = 0; k < 3; ++k)
                val += KR[r * 3 + k] * w->K[c * 3 + k];
            result[r * 6 + c] = joseph_left[r * 6 + c] + val;
        }
    }

    double outA[9]{};
    double outC[9]{};
    double outD[9]{};

    for (int r = 0; r < 3; ++r) {
        for (int c = r; c < 3; ++c) {
            const double a = 0.5 * (result[r * 6 + c] + result[c * 6 + r]);
            const double d = 0.5 * (result[(r + 3) * 6 + (c + 3)] + result[(c + 3) * 6 + (r + 3)]);
            outA[r * 3 + c] = a;
            outA[c * 3 + r] = a;
            outD[r * 3 + c] = d;
            outD[c * 3 + r] = d;
        }
        for (int c = 0; c < 3; ++c)
            outC[r * 3 + c] = result[r * 6 + (c + 3)];
    }

    for (int i = 0; i < 9; ++i) {
        if (!gpu_finite(outA[i]) || !gpu_finite(outC[i]) || !gpu_finite(outD[i]))
            return false;
        w->corrected_A[i] = outA[i];
        w->corrected_C[i] = outC[i];
        w->corrected_D[i] = outD[i];
    }

    return true;
}

} // namespace kf::ekf::original::gpu_detail
