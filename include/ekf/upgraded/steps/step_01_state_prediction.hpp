#pragma once

#include "ekf/ekf_types.hpp"

namespace kf::ekf::upgraded::steps {

void predict_state(
    EKFState& state,
    double delta_time
);

} // namespace kf::ekf::upgraded::steps
