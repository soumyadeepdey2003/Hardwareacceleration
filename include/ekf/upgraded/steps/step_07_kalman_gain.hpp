#pragma once

#include "ekf/ekf_types.hpp"

namespace kf::ekf::upgraded {

bool calculate_kalman_gain(
    const EkfCovariance& predicted_covariance,
    const EkfMeasurementJacobian& jacobian,
    const EkfInnovationCovariance& innovation_covariance,
    EkfKalmanGain& gain
);

}
