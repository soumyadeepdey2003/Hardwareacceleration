#include "ekf/upgraded/gpu/ekf_upgraded_gpu_stages.cuh"
namespace kf::ekf::upgraded::gpu_detail {
__device__ bool upgraded_ekf_gpu_stage_09_joseph_covariance_correction(UpgradedEkfGpuWorkspace* w) noexcept {
    if (!w) return false;
    double M[9]{}, N[9]{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            const double uh = w->K[3 * r + 0] * w->H[0 * 6 + c]
                            + w->K[3 * r + 1] * w->H[1 * 6 + c]
                            + w->K[3 * r + 2] * w->H[2 * 6 + c];
            const double vh = w->K[9 + 3 * r + 0] * w->H[0 * 6 + c]
                            + w->K[9 + 3 * r + 1] * w->H[1 * 6 + c]
                            + w->K[9 + 3 * r + 2] * w->H[2 * 6 + c];
            M[3 * r + c] = ((r == c) ? 1.0 : 0.0) - uh;
            N[3 * r + c] = -vh;
        }
    }

    double MA[9]{}, NA[9]{}, NC[9]{}, UR[9]{}, VR[9]{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double s_ma = 0.0, s_na = 0.0, s_nc = 0.0, s_ur = 0.0, s_vr = 0.0;
            for (int m = 0; m < 3; ++m) {
                s_ma += M[3 * r + m] * w->predicted_A[3 * m + c];
                s_na += N[3 * r + m] * w->predicted_A[3 * m + c];
                s_nc += N[3 * r + m] * w->predicted_C[3 * m + c];
                s_ur += w->K[3 * r + m] * w->measurement_R[3 * m + c];
                s_vr += w->K[9 + 3 * r + m] * w->measurement_R[3 * m + c];
            }
            MA[3 * r + c] = s_ma; NA[3 * r + c] = s_na; NC[3 * r + c] = s_nc;
            UR[3 * r + c] = s_ur; VR[3 * r + c] = s_vr;
        }
    }

    for (int r = 0; r < 3; ++r) {
        for (int c = r; c < 3; ++c) {
            double val = 0.0;
            for (int m = 0; m < 3; ++m)
                val += MA[3 * r + m] * M[3 * c + m] + UR[3 * r + m] * w->K[3 * c + m];
            if (!gpu_finite(val)) return false;
            w->corrected_A[3 * r + c] = w->corrected_A[3 * c + r] = val;
        }
    }

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double val = 0.0;
            for (int m = 0; m < 3; ++m)
                val += MA[3 * r + m] * N[3 * c + m] + M[3 * r + m] * w->predicted_C[3 * m + c] + UR[3 * r + m] * w->K[9 + 3 * c + m];
            if (!gpu_finite(val)) return false;
            w->corrected_C[3 * r + c] = val;
        }
    }

    for (int r = 0; r < 3; ++r) {
        for (int c = r; c < 3; ++c) {
            double val = w->predicted_D[3 * r + c] + NC[3 * r + c] + NC[3 * c + r];
            for (int m = 0; m < 3; ++m)
                val += NA[3 * r + m] * N[3 * c + m] + VR[3 * r + m] * w->K[9 + 3 * c + m];
            if (!gpu_finite(val)) return false;
            w->corrected_D[3 * r + c] = w->corrected_D[3 * c + r] = val;
        }
    }
    return true;
}
}
