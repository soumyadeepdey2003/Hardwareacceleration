#pragma once

#include "common/lkf_types.hpp"

#include "lkf/upgraded/steps/step_01_state_prediction.hpp"
#include "lkf/upgraded/steps/step_02_covariance_prediction.hpp"
#include "lkf/upgraded/steps/step_03_innovation_calculation.hpp"
#include "lkf/upgraded/steps/step_04_innovation_covariance.hpp"
#include "lkf/upgraded/steps/step_05_kalman_gain.hpp"
#include "lkf/upgraded/steps/step_06_state_correction.hpp"
#include "lkf/upgraded/steps/step_07_joseph_covariance_correction.hpp"

namespace kf::lkf::upgraded {
using kf::common::LkfState;
using kf::common::LkfCovariance;
using kf::common::LkfMeasurement;

// Complete one upgraded seven-stage LKF update.
// acceleration_variance represents sigma_a^2.
// Outputs are committed only when the complete update succeeds.
bool upgraded_lkf_step(
    const LkfState& previous_state,
    const LkfCovariance& previous_covariance,
    const LkfMeasurement& measurement,
    double dt,
    double acceleration_variance,
    LkfState& corrected_state,
    LkfCovariance& corrected_covariance
);
}
