#include "ekf/upgraded/ekf_upgraded.hpp"

#include <cmath>

namespace kf::ekf::upgraded {

bool predict_state(
    const EkfState& previous,
    double dt,
    EkfState& predicted)
{
    if (!std::isfinite(dt) || dt < 0.0)
        return false;

    for (double v : previous.value)
        if (!std::isfinite(v))
            return false;

    EkfState result{};

    result.value[0] = previous.value[0] + dt * previous.value[3];
    result.value[1] = previous.value[1] + dt * previous.value[4];
    result.value[2] = previous.value[2] + dt * previous.value[5];

    result.value[3] = previous.value[3];
    result.value[4] = previous.value[4];
    result.value[5] = previous.value[5];

    for (double v : result.value)
        if (!std::isfinite(v))
            return false;

    predicted = result;
    return true;
}

} // namespace kf::ekf::upgraded
