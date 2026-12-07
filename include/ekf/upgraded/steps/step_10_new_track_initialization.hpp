#pragma once
#include "ekf/upgraded/ekf_upgraded_types.hpp"
namespace kf::ekf::upgraded {
bool initialize_new_track(const Measurement& measurement, const InitializationParameters& parameters, State& initial_state, Covariance& initial_covariance) noexcept;
}
