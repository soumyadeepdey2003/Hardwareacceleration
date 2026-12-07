#pragma once
#include "ekf/upgraded/ekf_upgraded_types.hpp"

namespace kf::ekf::upgraded {

bool initialize_track(
    const Measurement& measurement,
    const Covariance& initial_covariance,
    kf::common::EkfTrack& track
);

}
