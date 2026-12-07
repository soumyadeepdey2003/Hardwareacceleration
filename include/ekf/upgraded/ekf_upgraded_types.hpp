#pragma once

#include "ekf/ekf_types.hpp"

namespace kf::ekf::upgraded {

using EkfState = kf::common::EkfState;
using EkfCovariance = kf::common::EkfCovariance;
using EkfMeasurement = kf::common::EkfMeasurement;
using EkfTrack = kf::common::EkfTrack;
using EkfWorkspace = kf::common::EkfWorkspace;
using EkfInnovation = kf::common::EkfInnovation;
using EkfKalmanGain = kf::common::EkfKalmanGain;
using EkfJacobian = kf::common::EkfJacobian;
using EkfInnovationCovariance =
    kf::common::EkfInnovationCovariance;

using State = EkfState;
using Covariance = EkfCovariance;
using Measurement = EkfMeasurement;
using Workspace = EkfWorkspace;
using Innovation = EkfInnovation;
using KalmanGain = EkfKalmanGain;
using Jacobian = EkfJacobian;
using InnovationCovariance = EkfInnovationCovariance;

}
