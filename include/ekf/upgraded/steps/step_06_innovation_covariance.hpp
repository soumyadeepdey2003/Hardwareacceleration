#pragma once

#include "ekf/ekf_types.hpp"

namespace kf::ekf::upgraded {

bool calculate_innovation_covariance(
    const EkfCovariance& predicted_covariance,
    const EkfMeasurementJacobian& jacobian,
    const EkfMeasurementCovariance& measurement_covariance,
    EkfInnovationCovariance& innovation_covariance
);

}
