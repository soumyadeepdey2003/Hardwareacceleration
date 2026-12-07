#pragma once
#include "lkf_upgraded_types.hpp"
#include "steps/step_01_state_prediction.hpp"
#include "steps/step_02_covariance_prediction.hpp"
#include "steps/step_03_innovation_calculation.hpp"
#include "steps/step_04_innovation_covariance.hpp"
#include "steps/step_05_kalman_gain.hpp"
#include "steps/step_06_state_correction.hpp"
#include "steps/step_07_joseph_covariance_correction.hpp"
#include <cstddef>

namespace kf::lkf::upgraded {

bool update(const Track&, const Measurement&, const Parameters&, Track&);

bool upgraded_sequential_step(
    Track& track,
    const Measurement& measurement,
    const Parameters& params
);

bool upgraded_parallel_step(
    const Track* input_tracks,
    const Measurement* measurements,
    std::size_t count,
    const Parameters& params,
    Track* output_tracks
);

} // namespace kf::lkf::upgraded
