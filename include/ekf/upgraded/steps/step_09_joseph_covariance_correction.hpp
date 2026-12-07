#pragma once
#include "ekf/upgraded/ekf_upgraded_types.hpp"
namespace kf::ekf::upgraded {
bool correct_covariance_joseph(const Covariance& predicted_covariance, const KalmanGain& gain, const MeasurementJacobian& jacobian, const Matrix3& measurement_R, Covariance& corrected_covariance) noexcept;
}
