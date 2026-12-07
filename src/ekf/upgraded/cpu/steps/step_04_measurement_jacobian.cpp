#include "ekf/upgraded/steps/step_04_measurement_jacobian.hpp"
#include <cmath>
namespace kf::ekf::upgraded {
bool compute_measurement_jacobian(const State& s, double rxy, double range, MeasurementJacobian& H) noexcept {
    if (!(rxy > 0.0) || !(range > 0.0) || !std::isfinite(rxy) || !std::isfinite(range)) return false;
    const double x = s.value[0], y = s.value[1], z = s.value[2];
    const double eta_xy = 1.0 / rxy;
    const double eta_r = 1.0 / range;
    const double eta_xy2 = eta_xy * eta_xy;
    const double eta_r2 = eta_r * eta_r;
    const double eta_r2xy = eta_r2 * eta_xy;

    H.fill(0.0);
    H[0] = x * eta_r;
    H[1] = y * eta_r;
    H[2] = z * eta_r;

    H[6] = -y * eta_xy2;
    H[7] = x * eta_xy2;

    H[12] = -x * z * eta_r2xy;
    H[13] = -y * z * eta_r2xy;
    H[14] = rxy * eta_r2;

    for (double v : H) if (!std::isfinite(v)) return false;
    return true;
}
}
