#pragma once

#include "ekf/ekf_types.hpp"

namespace kf::ekf::upgraded::steps {

void calculate_innovation(
    const EKFMeasurement& measurement,
    const EKFMeasurement& predicted_measurement,
    EKFInnovation& innovation
);

} // namespace kf::ekf::upgraded::steps
