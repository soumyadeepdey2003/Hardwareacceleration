#pragma once

#include "ekf/ekf_types.hpp"

namespace kf::ekf::upgraded {

using State = EkfState;
using Covariance = EkfCovariance;
using Measurement = EkfMeasurement;
using MeasurementJacobian = EkfMeasurementJacobian;
using Innovation = EkfInnovation;
using InnovationCovariance = EkfInnovationCovariance;
using KalmanGain = EkfKalmanGain;

}
