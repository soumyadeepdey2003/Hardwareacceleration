#pragma once
#include "common/lkf_types.hpp"

namespace kf::lkf::upgraded {
using kf::common::LkfState;
using kf::common::LkfInnovation;
using kf::common::LkfKalmanGain;

// Scalar state correction:
// x(+) = x(-) + K*y.
void correct_state(
    const LkfState& predicted,
    const LkfInnovation& innovation,
    const LkfKalmanGain& gain,
    LkfState& corrected
);
}
