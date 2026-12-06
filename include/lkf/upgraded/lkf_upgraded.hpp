#pragma once
#include "lkf_upgraded_types.hpp"
#include "steps/step_01_state_prediction.hpp"
#include "steps/step_02_covariance_prediction.hpp"
#include "steps/step_03_innovation_calculation.hpp"
#include "steps/step_04_innovation_covariance.hpp"
#include "steps/step_05_kalman_gain.hpp"
#include "steps/step_06_state_correction.hpp"
#include "steps/step_07_joseph_covariance_correction.hpp"

namespace kf::lkf::upgraded {
bool update(const Track&, const Measurement&, const Parameters&, Track&);
}
