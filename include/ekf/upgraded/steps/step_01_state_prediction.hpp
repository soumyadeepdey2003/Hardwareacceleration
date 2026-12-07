#pragma once
#include "ekf/upgraded/ekf_upgraded_types.hpp"
namespace kf::ekf::upgraded {
bool predict_state(const State& input_state, double dt, State& predicted_state) noexcept;
}
