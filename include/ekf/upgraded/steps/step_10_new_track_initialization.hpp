#pragma once

#include "ekf/ekf_types.hpp"

namespace kf::ekf::upgraded {

bool initialize_new_track(
    const EkfMeasurement& measurement,
    const EkfInitializationParameters& parameters,
    EkfState& initial_state,
    EkfCovariance& initial_covariance
);

}
