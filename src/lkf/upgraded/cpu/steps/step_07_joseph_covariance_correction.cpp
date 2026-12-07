#include "lkf/upgraded/steps/step_07_joseph_covariance_correction.hpp"

namespace kf::lkf::upgraded {

void correct_covariance(const Covariance& p, const Measurement& z, const KalmanGain& k, Covariance& o) {
    // M = I_3 - U, N = -V
    double M[9]{};
    double N[9]{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            const double u = k.value[3 * r + c];
            const double v = k.value[9 + 3 * r + c];
            M[3 * r + c] = ((r == c) ? 1.0 : 0.0) - u;
            N[3 * r + c] = -v;
        }
    }

    // Intermediate reusable products: MA = M * A^-, NA = N * A^-, NC = N * C^-
    // UR = U * R, VR = V * R
    double MA[9]{}, NA[9]{}, NC[9]{}, UR[9]{}, VR[9]{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double s_ma = 0.0, s_na = 0.0, s_nc = 0.0, s_ur = 0.0, s_vr = 0.0;
            for (int m = 0; m < 3; ++m) {
                const double m_rm = M[3 * r + m];
                const double n_rm = N[3 * r + m];
                const double u_rm = k.value[3 * r + m];
                const double v_rm = k.value[9 + 3 * r + m];
                const double a_mc = p.A[3 * m + c];
                const double c_mc = p.C[3 * m + c];
                const double r_mc = z.R[3 * m + c];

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

    // A^+ = MA * M^T + UR * U^T (symmetric)
    for (int r = 0; r < 3; ++r) {
        for (int c = r; c < 3; ++c) {
            double val = 0.0;
            for (int m = 0; m < 3; ++m) {
                val += MA[3 * r + m] * M[3 * c + m]
                     + UR[3 * r + m] * k.value[3 * c + m];
            }
            o.A[3 * r + c] = val;
            o.A[3 * c + r] = val;
        }
    }

    // C^+ = MA * N^T + M * C^- + UR * V^T
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double val = 0.0;
            for (int m = 0; m < 3; ++m) {
                val += MA[3 * r + m] * N[3 * c + m]
                     + M[3 * r + m] * p.C[3 * m + c]
                     + UR[3 * r + m] * k.value[9 + 3 * c + m];
            }
            o.C[3 * r + c] = val;
        }
    }

    // D^+ = NA * N^T + NC + NC^T + D^- + VR * V^T (symmetric)
    for (int r = 0; r < 3; ++r) {
        for (int c = r; c < 3; ++c) {
            double val = p.D[3 * r + c] + NC[3 * r + c] + NC[3 * c + r];
            for (int m = 0; m < 3; ++m) {
                val += NA[3 * r + m] * N[3 * c + m]
                     + VR[3 * r + m] * k.value[9 + 3 * c + m];
            }
            o.D[3 * r + c] = val;
            o.D[3 * c + r] = val;
        }
    }
}

} // namespace kf::lkf::upgraded
