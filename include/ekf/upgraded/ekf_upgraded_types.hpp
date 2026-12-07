#pragma once

#include "ekf/ekf_types.hpp"

namespace kf::ekf::upgraded {

using State = kf::common::EkfState;
using Covariance = kf::common::EkfCovariance;
using Measurement = kf::common::EkfMeasurement;
using Workspace = kf::common::EkfWorkspace;
using Innovation = kf::common::EkfInnovation;
using KalmanGain = kf::common::EkfKalmanGain;
using Jacobian = kf::common::EkfJacobian;
using InnovationCovariance = kf::common::EkfInnovationCovariance;

}
