#pragma once

#include "common/lkf_types.hpp"

namespace kf::lkf::original {

using kf::common::LkfState;
using kf::common::LkfInnovation;
using kf::common::LkfKalmanGain;

// State correction:
// x(+) = x(-) + K*y.
void correct_state(
    const LkfState& predicted,
    const LkfInnovation& innovation,
    const LkfKalmanGain& gain,
    LkfState& corrected
);

} // namespace kf::lkf::original
