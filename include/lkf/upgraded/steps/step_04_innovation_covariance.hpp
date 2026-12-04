#pragma once
#include "common/lkf_types.hpp"

namespace kf::lkf::upgraded {
using kf::common::LkfCovariance;
using kf::common::LkfMeasurement;
using kf::common::LkfInnovationCovariance;

// Calculate the six unique elements of symmetric S:
// S = A(-) + R.
void calculate_innovation_covariance(
    const LkfCovariance& predicted,
    const LkfMeasurement& measurement,
    LkfInnovationCovariance& innovation_covariance
);
}
