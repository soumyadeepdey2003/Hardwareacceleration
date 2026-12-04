#pragma once
#include "common/lkf_types.hpp"

namespace kf::lkf::upgraded {
using kf::common::LkfCovariance;

// Scalar block covariance prediction.
// acceleration_variance is sigma_a^2, not its square root.
void predict_covariance(
    const LkfCovariance& previous,
    double dt,
    double acceleration_variance,
    LkfCovariance& predicted
);
}
