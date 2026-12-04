#pragma once

#include "ekf/ekf_types.hpp"

namespace kf::ekf::upgraded::steps {

void compute_measurement_jacobian(
    const EKFState& state,
    EKFMeasurementJacobian& jacobian
);

} // namespace kf::ekf::upgraded::steps
