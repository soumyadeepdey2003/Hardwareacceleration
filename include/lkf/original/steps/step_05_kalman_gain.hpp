#pragma once

#include "common/lkf_types.hpp"

namespace kf::lkf::original {

using kf::common::LkfCovariance;
using kf::common::LkfInnovationCovariance;
using kf::common::LkfKalmanGain;

// Calculate K = P(-)*H^T*S^-1.
// Returns false when the innovation covariance cannot be solved.
bool calculate_kalman_gain(
    const LkfCovariance& predicted,
    const LkfInnovationCovariance& innovation_covariance,
    LkfKalmanGain& gain
);

} // namespace kf::lkf::original
