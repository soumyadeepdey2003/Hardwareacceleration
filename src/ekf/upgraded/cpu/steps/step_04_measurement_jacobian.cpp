#include "ekf/upgraded/ekf_upgraded.hpp"

#include <cmath>

namespace kf::ekf::upgraded {

bool calculate_measurement_jacobian(
    const EkfState& predicted,
    EkfWorkspace& workspace)
{
    const double x = predicted.value[0];
    const double y = predicted.value[1];
    const double z = predicted.value[2];

    const double rxy = workspace.rxy;
    const double range = workspace.range;

    if (!(rxy > 0.0) ||
        !(range > 0.0) ||
        !std::isfinite(rxy) ||
        !std::isfinite(range))
        return false;

    // Calculate reciprocal values once and reuse.
    const double eta_xy = 1.0 / rxy;
    const double eta_range = 1.0 / range;

    const double eta_xy2 = eta_xy * eta_xy;
    const double eta_range2 = eta_range * eta_range;
    const double eta_range2xy = eta_range2 * eta_xy;

    EkfJacobian H{};

    // Range derivatives.
    H[0] = x * eta_range;
    H[1] = y * eta_range;
    H[2] = z * eta_range;

    // Azimuth derivatives.
    H[6] = (-y) * eta_xy2;
    H[7] = x * eta_xy2;
    H[8] = 0.0;

    // Elevation derivatives.
    H[12] = (-x * z) * eta_range2xy;
    H[13] = (-y * z) * eta_range2xy;
    H[14] = rxy * eta_range2;

    // Velocity columns remain zero.
    for (double value : H)
        if (!std::isfinite(value))
            return false;

    workspace.eta_xy = eta_xy;
    workspace.eta_range = eta_range;
    workspace.eta_xy2 = eta_xy2;
    workspace.eta_range2 = eta_range2;
    workspace.eta_range2xy = eta_range2xy;
    workspace.H = H;

    return true;
}

} // namespace kf::ekf::upgraded
