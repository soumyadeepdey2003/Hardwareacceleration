#pragma once

#include "common/lkf_types.hpp"

namespace kf::lkf::original {

using kf::common::LkfCovariance;

// Covariance prediction:
// P(-) = F(dt) * P(+) * F(dt)^T + Q.
void predict_covariance(
    const LkfCovariance& previous,
    double dt,
    double acceleration_noise_std,
    LkfCovariance& predicted
);

} // namespace kf::lkf::original
