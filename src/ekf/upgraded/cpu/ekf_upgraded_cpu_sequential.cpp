#include "ekf/upgraded/ekf_upgraded.hpp"

namespace kf::ekf::upgraded {

bool upgraded_sequential_step(Track& track, const Measurement& measurement, const Parameters& params) noexcept {
    Track updated{};
    return update(track, measurement, params, updated) ? (track = updated, true) : false;
}

} // namespace kf::ekf::upgraded
