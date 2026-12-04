#pragma once
#include "common/lkf_types.hpp"

namespace kf::lkf::upgraded {
using kf::common::LkfCovariance;
using kf::common::LkfInnovationCovariance;
using kf::common::LkfKalmanGain;

// Solve the six right-hand-side systems using the report's
// ordered matrix-structure detector:
// identity, diagonal, block diagonal, triangular,
// Cholesky SPD, then general pivoted elimination.
//
// The predicted A(-) and C(-) blocks must remain unchanged.
// Returns false if S is invalid or cannot be solved.
bool calculate_kalman_gain(
    const LkfCovariance& predicted,
    const LkfInnovationCovariance& innovation_covariance,
    LkfKalmanGain& gain
);
}
