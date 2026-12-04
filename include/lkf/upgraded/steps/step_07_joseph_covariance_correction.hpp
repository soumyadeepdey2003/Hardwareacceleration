#pragma once
#include "common/lkf_types.hpp"

namespace kf::lkf::upgraded {
using kf::common::LkfCovariance;
using kf::common::LkfMeasurement;
using kf::common::LkfKalmanGain;

// Expanded scalar Joseph covariance correction.
// Uses the report's retained lambda, eta, e, n, phi, O and J
// intermediate quantities and preserves the A/C/D block layout.
void correct_covariance(
    const LkfCovariance& predicted,
    const LkfMeasurement& measurement,
    const LkfKalmanGain& gain,
    LkfCovariance& corrected
);
}
