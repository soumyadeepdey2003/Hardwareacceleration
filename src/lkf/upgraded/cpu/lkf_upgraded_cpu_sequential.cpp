#include "lkf/upgraded/lkf_upgraded.hpp"
#include <cmath>

namespace kf::lkf::upgraded {

bool upgraded_sequential_step(
    Track& track,
    const Measurement& measurement,
    const Parameters& params)
{
    if (!std::isfinite(params.dt) || params.dt < 0.0 ||
        !std::isfinite(params.acceleration_noise_std) || params.acceleration_noise_std < 0.0)
        return false;

    Track updated{};
    return update(track, measurement, params, updated) ? (track = updated, true) : false;
}

} // namespace kf::lkf::upgraded
