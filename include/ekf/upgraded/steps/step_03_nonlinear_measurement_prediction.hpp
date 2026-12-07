#pragma once
#include "ekf/upgraded/ekf_upgraded_types.hpp"
namespace kf::ekf::upgraded {
bool predict_measurement(const State& predicted_state, PredictedMeasurement& predicted_measurement, double* out_qxy = nullptr, double* out_rxy = nullptr, double* out_range = nullptr) noexcept;
}
