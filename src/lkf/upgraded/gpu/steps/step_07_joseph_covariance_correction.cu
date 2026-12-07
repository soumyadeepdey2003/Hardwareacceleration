#include "lkf/upgraded/gpu/lkf_upgraded_gpu_stages.cuh"

namespace kf::lkf::upgraded::gpu_detail {

__device__ bool upgraded_lkf_gpu_stage_07_joseph_covariance_correction(
    UpgradedLkfGpuWorkspace* w) noexcept
{
    if (!w)
        return false;

    double M[9]{};
    double N[9]{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            const double u = w->K[3 * r + c];
            const double v = w->K[9 + 3 * r + c];
            M[3 * r + c] = ((r == c) ? 1.0 : 0.0) - u;
            N[3 * r + c] = -v;
        }
    }

    double MA[9]{}, NA[9]{}, NC[9]{}, UR[9]{}, VR[9]{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double s_ma = 0.0, s_na = 0.0, s_nc = 0.0, s_ur = 0.0, s_vr = 0.0;
            for (int m = 0; m < 3; ++m) {
                const double m_rm = M[3 * r + m];
                const double n_rm = N[3 * r + m];
                const double u_rm = w->K[3 * r + m];
                const double v_rm = w->K[9 + 3 * r + m];
                const double a_mc = w->predicted_A[3 * m + c];
                const double c_mc = w->predicted_C[3 * m + c];
                const double r_mc = w->measurement_R[3 * m + c];

                s_ma += m_rm * a_mc;
                s_na += n_rm * a_mc;
                s_nc += n_rm * c_mc;
                s_ur += u_rm * r_mc;
                s_vr += v_rm * r_mc;
            }
            MA[3 * r + c] = s_ma;
            NA[3 * r + c] = s_na;
            NC[3 * r + c] = s_nc;
            UR[3 * r + c] = s_ur;
            VR[3 * r + c] = s_vr;
        }
    }

    for (int r = 0; r < 3; ++r) {
        for (int c = r; c < 3; ++c) {
            double val = 0.0;
            for (int m = 0; m < 3; ++m) {
                val += MA[3 * r + m] * M[3 * c + m]
                     + UR[3 * r + m] * w->K[3 * c + m];
            }
            if (!gpu_finite(val)) return false;
            w->corrected_A[3 * r + c] = val;
            w->corrected_A[3 * c + r] = val;
        }
    }

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double val = 0.0;
            for (int m = 0; m < 3; ++m) {
                val += MA[3 * r + m] * N[3 * c + m]
                     + M[3 * r + m] * w->predicted_C[3 * m + c]
                     + UR[3 * r + m] * w->K[9 + 3 * c + m];
            }
            if (!gpu_finite(val)) return false;
            w->corrected_C[3 * r + c] = val;
        }
    }

    for (int r = 0; r < 3; ++r) {
        for (int c = r; c < 3; ++c) {
            double val = w->predicted_D[3 * r + c] + NC[3 * r + c] + NC[3 * c + r];
            for (int m = 0; m < 3; ++m) {
                val += NA[3 * r + m] * N[3 * c + m]
                     + VR[3 * r + m] * w->K[9 + 3 * c + m];
            }
            if (!gpu_finite(val)) return false;
            w->corrected_D[3 * r + c] = val;
            w->corrected_D[3 * c + r] = val;
        }
    }

    return true;
}

} // namespace kf::lkf::upgraded::gpu_detail
