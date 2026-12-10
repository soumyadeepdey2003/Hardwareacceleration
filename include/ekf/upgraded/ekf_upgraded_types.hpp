#pragma once

#include "ekf/ekf_types.hpp"

namespace kf::ekf::upgraded {
using EkfTrack = kf::common::EkfTrack;
using EkfMeasurement = kf::common::EkfMeasurement;

using State = kf::common::EkfState;
using Covariance = kf::common::EkfCovariance;
using Measurement = kf::common::EkfMeasurement;
using PredictedMeasurement = kf::common::EkfPredictedMeasurement;
using MeasurementJacobian = kf::common::EkfJacobian;
using Innovation = kf::common::EkfInnovation;
using InnovationCovariance = kf::common::EkfInnovationCovariance;
using KalmanGain = kf::common::EkfKalmanGain;
using Track = kf::common::EkfTrack;
using Matrix3 = kf::common::EkfMatrix3;

struct Parameters {
    double dt = 0.1;
    double acceleration_noise_std = 1.0;
};

struct InitializationParameters {
    Covariance initial_covariance{};
};

} // namespace kf::ekf::upgraded
