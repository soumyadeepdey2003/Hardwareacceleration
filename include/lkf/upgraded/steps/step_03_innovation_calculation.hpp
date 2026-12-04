#pragma once
#include "common/lkf_types.hpp"

namespace kf::lkf::upgraded {
using kf::common::LkfState;
using kf::common::LkfMeasurement;
using kf::common::LkfInnovation;

// Cartesian innovation using negative summation:
// y = z + (-x_position_prediction).
void calculate_innovation(
    const LkfState& predicted,
    const LkfMeasurement& measurement,
    LkfInnovation& innovation
);
}
