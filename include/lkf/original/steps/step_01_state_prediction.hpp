#pragma once

#include "common/lkf_types.hpp"

namespace kf::lkf::original {

using kf::common::LkfState;

// Constant-velocity state prediction:
// x(-) = F(dt) * x(+).
void predict_state(
    const LkfState& previous,
    double dt,
    LkfState& predicted
);

} // namespace kf::lkf::original
