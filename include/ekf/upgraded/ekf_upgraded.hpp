#pragma once

#include "ekf/upgraded/ekf_upgraded_types.hpp"
#include "ekf/upgraded/ekf_upgraded_workspace.hpp"
#include "ekf/upgraded/steps/step_01_state_prediction.hpp"
#include "ekf/upgraded/steps/step_02_covariance_prediction.hpp"
#include "ekf/upgraded/steps/step_03_nonlinear_measurement_prediction.hpp"
#include "ekf/upgraded/steps/step_04_measurement_jacobian.hpp"
#include "ekf/upgraded/steps/step_05_innovation_calculation.hpp"
#include "ekf/upgraded/steps/step_06_innovation_covariance.hpp"
#include "ekf/upgraded/steps/step_07_kalman_gain.hpp"
#include "ekf/upgraded/steps/step_08_state_correction.hpp"
#include "ekf/upgraded/steps/step_09_joseph_covariance_correction.hpp"
#include "ekf/upgraded/steps/step_10_new_track_initialization.hpp"
#include <cstddef>

namespace kf::ekf::upgraded {

bool update(const Track& input, const Measurement& measurement, const Parameters& params, Track& output) noexcept;

bool upgraded_sequential_step(Track& track, const Measurement& measurement, const Parameters& params) noexcept;

bool upgraded_parallel_step(
    const Track* input_tracks,
    const Measurement* measurements,
    std::size_t count,
    const Parameters& params,
    Track* output_tracks) noexcept;

} // namespace kf::ekf::upgraded
