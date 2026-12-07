#include "ekf/upgraded/ekf_upgraded.hpp"

#include <cmath>

namespace kf::ekf::upgraded {

bool predict_measurement(
    const EkfState& predicted,
    EkfWorkspace& workspace)
{
    const double x = predicted.value[0];
    const double y = predicted.value[1];
    const double z = predicted.value[2];

    if (!std::isfinite(x) ||
        !std::isfinite(y) ||
        !std::isfinite(z))
        return false;

    // Reuse horizontal squared distance.
    const double qxy = x * x + y * y;

    if (!(qxy > 0.0) || !std::isfinite(qxy))
        return false;

    const double rxy = std::sqrt(qxy);
    const double range = std::sqrt(qxy + z * z);

    if (!(rxy > 0.0) ||
        !(range > 0.0) ||
        !std::isfinite(range))
        return false;

    const double azimuth = std::atan2(y, x);
    const double elevation = std::atan2(z, rxy);

    EkfPredictedMeasurement measurement{};

    measurement.value[0] = range;
    measurement.value[1] = azimuth;
    measurement.value[2] = elevation;

    workspace.qxy = qxy;
    workspace.rxy = rxy;
    workspace.range = range;
    workspace.predicted_measurement = measurement;

    return true;
}

} // namespace kf::ekf::upgraded
