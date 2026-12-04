#pragma once
#include "common/lkf_types.hpp"

namespace kf::lkf::upgraded {
using kf::common::LkfState;

// Scalar constant-velocity prediction.
// x(-) = x(+) + dt * v(+).
void predict_state(
    const LkfState& previous,
    double dt,
    LkfState& predicted
);
}
