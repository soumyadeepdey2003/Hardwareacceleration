#pragma once

#include "ekf/ekf_types.hpp"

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
