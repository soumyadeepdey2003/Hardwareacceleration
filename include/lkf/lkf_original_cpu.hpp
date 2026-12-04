#pragma once

#include "lkf/lkf_types.hpp"

namespace kf::lkf::original::cpu {

// Stage 1: Constant-velocity state prediction.
bool predict_state(
    const State& previous,
    double dt,
    State& predicted
);

// Stage 2: Block covariance prediction.
bool predict_covariance(
    const Covariance& previous,
    const FilterParameters& parameters,
    Covariance& predicted
);

// Stage 3: Cartesian measurement innovation.
bool calculate_innovation(
    const State& predicted,
    const Measurement& measurement,
    Innovation& innovation
);

} // namespace kf::lkf::original::cpu