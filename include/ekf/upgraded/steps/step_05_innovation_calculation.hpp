#pragma once
#include "ekf/upgraded/ekf_upgraded_types.hpp"
namespace kf::ekf::upgraded {
bool calculate_innovation(const Measurement& measurement, const PredictedMeasurement& predicted_measurement, Innovation& innovation) noexcept;
}
