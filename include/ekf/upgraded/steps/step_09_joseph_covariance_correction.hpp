#pragma once

#include "ekf/ekf_types.hpp"

namespace kf::ekf::upgraded {

void correct_covariance_joseph(
    const EkfCovariance& predicted_covariance,
    const EkfKalmanGain& gain,
    const EkfMeasurementJacobian& jacobian,
    const EkfMeasurementCovariance& measurement_covariance,
    EkfCovariance& corrected_covariance
);

}
