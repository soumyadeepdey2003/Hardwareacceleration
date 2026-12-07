#include "ekf/upgraded/steps/step_06_innovation_covariance.hpp"
#include <cmath>
namespace kf::ekf::upgraded {
bool calculate_innovation_covariance(const Covariance& p, const MeasurementJacobian& H, const Matrix3& R, InnovationCovariance& out) noexcept {
    // Exploits H = [H_p  0_{3x3}], so H P^- H^T = H_p A^- H_p^T
    double HA[9]{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            HA[3 * r + c] = H[6 * r + 0] * p.A[0 * 3 + c]
                          + H[6 * r + 1] * p.A[1 * 3 + c]
                          + H[6 * r + 2] * p.A[2 * 3 + c];
        }
    }
    for (int r = 0; r < 3; ++r) {
        for (int c = r; c < 3; ++c) {
            const double hph = HA[3 * r + 0] * H[6 * c + 0]
                             + HA[3 * r + 1] * H[6 * c + 1]
                             + HA[3 * r + 2] * H[6 * c + 2];
            const double val = hph + 0.5 * (R[3 * r + c] + R[3 * c + r]);
            if (!std::isfinite(val)) return false;
            out.S[3 * r + c] = out.S[3 * c + r] = val;
        }
    }
    return true;
}
}
