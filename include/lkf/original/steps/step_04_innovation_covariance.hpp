#pragma once

#include "common/lkf_types.hpp"

namespace kf::lkf::original {

using kf::common::LkfCovariance;
using kf::common::LkfMeasurement;
using kf::common::LkfInnovationCovariance;

// Innovation covariance:
// S = H*P(-)*H^T + R.
void calculate_innovation_covariance(
    const LkfCovariance& predicted,
    const LkfMeasurement& measurement,
    LkfInnovationCovariance& innovation_covariance
);

} // namespace kf::lkf::original
