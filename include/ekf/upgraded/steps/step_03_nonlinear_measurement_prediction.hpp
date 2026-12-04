#pragma once

#include "ekf/ekf_types.hpp"

namespace kf::ekf::upgraded::steps {

void predict_measurement(
    const EKFState& state,
    EKFMeasurement& predicted_measurement
);

} // namespace kf::ekf::upgraded::steps
