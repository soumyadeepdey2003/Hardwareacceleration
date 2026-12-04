#pragma once

#include "common/lkf_types.hpp"

#include "lkf/original/steps/step_01_state_prediction.hpp"
#include "lkf/original/steps/step_02_covariance_prediction.hpp"
#include "lkf/original/steps/step_03_innovation_calculation.hpp"
#include "lkf/original/steps/step_04_innovation_covariance.hpp"
#include "lkf/original/steps/step_05_kalman_gain.hpp"
#include "lkf/original/steps/step_06_state_correction.hpp"
#include "lkf/original/steps/step_07_joseph_covariance_correction.hpp"

namespace kf::lkf::original {

// Complete one conventional LKF update using the seven
// independently implemented stage functions.
//
// acceleration_variance represents sigma_a squared.
// Outputs are committed only after the entire update succeeds.

bool original_lkf_step(
    const LkfState& previous_state,
    const LkfCovariance& previous_covariance,
    const LkfMeasurement& measurement,
    double dt,
    double acceleration_variance,
    LkfState& corrected_state,
    LkfCovariance& corrected_covariance
);

} // namespace kf::lkf::original
