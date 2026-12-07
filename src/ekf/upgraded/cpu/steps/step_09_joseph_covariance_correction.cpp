#include "ekf/upgraded/steps/step_09_joseph_covariance_correction.hpp"
#include <cmath>
namespace kf::ekf::upgraded {
bool correct_covariance_joseph(const Covariance& p, const KalmanGain& gain, const MeasurementJacobian& H, const Matrix3& R, Covariance& out) noexcept {
    // M = I_3 - U * H_p, N = -V * H_p
    double M[9]{}, N[9]{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            const double uh = gain.K[3 * r + 0] * H[0 * 6 + c]
                            + gain.K[3 * r + 1] * H[1 * 6 + c]
                            + gain.K[3 * r + 2] * H[2 * 6 + c];
            const double vh = gain.K[9 + 3 * r + 0] * H[0 * 6 + c]
                            + gain.K[9 + 3 * r + 1] * H[1 * 6 + c]
                            + gain.K[9 + 3 * r + 2] * H[2 * 6 + c];
            M[3 * r + c] = ((r == c) ? 1.0 : 0.0) - uh;
            N[3 * r + c] = -vh;
        }
    }

    double MA[9]{}, NA[9]{}, NC[9]{}, UR[9]{}, VR[9]{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double s_ma = 0.0, s_na = 0.0, s_nc = 0.0, s_ur = 0.0, s_vr = 0.0;
            for (int m = 0; m < 3; ++m) {
                s_ma += M[3 * r + m] * p.A[3 * m + c];
                s_na += N[3 * r + m] * p.A[3 * m + c];
                s_nc += N[3 * r + m] * p.C[3 * m + c];
                s_ur += gain.K[3 * r + m] * R[3 * m + c];
                s_vr += gain.K[9 + 3 * r + m] * R[3 * m + c];
            }
            MA[3 * r + c] = s_ma; NA[3 * r + c] = s_na; NC[3 * r + c] = s_nc;
            UR[3 * r + c] = s_ur; VR[3 * r + c] = s_vr;
        }
    }

    for (int r = 0; r < 3; ++r) {
        for (int c = r; c < 3; ++c) {
            double val = 0.0;
            for (int m = 0; m < 3; ++m)
                val += MA[3 * r + m] * M[3 * c + m] + UR[3 * r + m] * gain.K[3 * c + m];
            if (!std::isfinite(val)) return false;
            out.A[3 * r + c] = out.A[3 * c + r] = val;
        }
    }

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double val = 0.0;
            for (int m = 0; m < 3; ++m)
                val += MA[3 * r + m] * N[3 * c + m] + M[3 * r + m] * p.C[3 * m + c] + UR[3 * r + m] * gain.K[9 + 3 * c + m];
            if (!std::isfinite(val)) return false;
            out.C[3 * r + c] = val;
        }
    }

    for (int r = 0; r < 3; ++r) {
        for (int c = r; c < 3; ++c) {
            double val = p.D[3 * r + c] + NC[3 * r + c] + NC[3 * c + r];
            for (int m = 0; m < 3; ++m)
                val += NA[3 * r + m] * N[3 * c + m] + VR[3 * r + m] * gain.K[9 + 3 * c + m];
            if (!std::isfinite(val)) return false;
            out.D[3 * r + c] = out.D[3 * c + r] = val;
        }
    }
    return true;
}
}
