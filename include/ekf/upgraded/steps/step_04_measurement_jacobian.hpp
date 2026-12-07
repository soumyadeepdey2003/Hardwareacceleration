#pragma once
#include "ekf/upgraded/ekf_upgraded_types.hpp"
namespace kf::ekf::upgraded {
bool compute_measurement_jacobian(const State& predicted_state, double rxy, double range, MeasurementJacobian& jacobian) noexcept;
}
