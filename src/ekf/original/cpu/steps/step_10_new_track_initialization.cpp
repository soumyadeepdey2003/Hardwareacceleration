#include "ekf/original/ekf_original.hpp"
#include <cmath>

namespace kf::ekf::original {

bool initialize_track(
    const EkfMeasurement& measurement,
    const EkfCovariance& initial_covariance,
    EkfTrack& track)
{
    if (!measurement.valid)
        return false;

    const double range = measurement.value[0];
    const double azimuth = measurement.value[1];
    const double elevation = measurement.value[2];

    if (!std::isfinite(range) ||
        !std::isfinite(azimuth) ||
        !std::isfinite(elevation) ||
        range <= 0.0)
        return false;

    const double cos_elevation = std::cos(elevation);

    EkfTrack result{};
    result.state.value[0] =
        range * cos_elevation * std::cos(azimuth);
    result.state.value[1] =
        range * cos_elevation * std::sin(azimuth);
    result.state.value[2] =
        range * std::sin(elevation);

    // Initial velocity is zero.
    result.state.value[3] = 0.0;
    result.state.value[4] = 0.0;
    result.state.value[5] = 0.0;

    for (double v : result.state.value)
        if (!std::isfinite(v))
            return false;

    result.covariance = initial_covariance;

    track = result;
    return true;
}

} // namespace kf::ekf::original
