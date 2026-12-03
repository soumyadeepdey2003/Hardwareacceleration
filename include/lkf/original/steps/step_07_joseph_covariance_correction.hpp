#pragma once

#include "common/lkf_types.hpp"

namespace kf::lkf::original {

using kf::common::LkfCovariance;
using kf::common::LkfMeasurement;
using kf::common::LkfKalmanGain;

// Joseph covariance correction:
// P(+) = (I-KH)P(-)(I-KH)^T + KRK^T.
void correct_covariance(
    const LkfCovariance& predicted,
    const LkfMeasurement& measurement,
    const LkfKalmanGain& gain,
    LkfCovariance& corrected
);

} // namespace kf::lkf::original
