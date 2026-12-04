#pragma once

#include "ekf/ekf_types.hpp"

namespace kf::ekf::upgraded::steps {

void predict_covariance(
    EKFCovariance& covariance,
    const EKFState& state,
    double delta_time,
    const EKFNoise& noise
);

} // namespace kf::ekf::upgraded::steps
