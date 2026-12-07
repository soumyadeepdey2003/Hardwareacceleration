#pragma once
#include "ekf/upgraded/ekf_upgraded_types.hpp"
namespace kf::ekf::upgraded {
bool correct_state(const State& predicted_state, const KalmanGain& gain, const Innovation& innovation, State& corrected_state) noexcept;
}
