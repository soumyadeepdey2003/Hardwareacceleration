#pragma once
#include "ekf/upgraded/ekf_upgraded_types.hpp"
namespace kf::ekf::upgraded {
bool calculate_kalman_gain(const Covariance& predicted_covariance, const MeasurementJacobian& jacobian, const InnovationCovariance& innovation_covariance, KalmanGain& gain) noexcept;
}
