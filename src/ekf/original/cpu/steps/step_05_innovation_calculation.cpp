#include "ekf/original/ekf_original.hpp"
#include <cmath>

namespace kf::ekf::original {

bool calculate_innovation(
    const EkfMeasurement& measurement,
    EkfWorkspace& workspace)
{
    if (!measurement.valid)
        return false;

    EkfInnovation result{};

    for (int i = 0; i < 3; ++i) {
        const double measured = measurement.value[i];
        const double predicted =
            workspace.predicted_measurement.value[i];

        if (!std::isfinite(measured) ||
            !std::isfinite(predicted))
            return false;

        result.value[i] = measured - predicted;
    }

    constexpr double TWO_PI =
        6.283185307179586476925286766559;

    result.value[1] = std::remainder(result.value[1], TWO_PI);

    for (double v : result.value)
        if (!std::isfinite(v))
            return false;

    workspace.innovation = result;
    return true;
}

} // namespace kf::ekf::original
