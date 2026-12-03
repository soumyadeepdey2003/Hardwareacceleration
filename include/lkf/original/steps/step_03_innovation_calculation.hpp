#pragma once

#include "common/lkf_types.hpp"

namespace kf::lkf::original {

using kf::common::LkfState;
using kf::common::LkfMeasurement;
using kf::common::LkfInnovation;

// Innovation:
// y = z - H*x(-), with H = [I3 0].
void calculate_innovation(
    const LkfState& predicted,
    const LkfMeasurement& measurement,
    LkfInnovation& innovation
);

} // namespace kf::lkf::original
