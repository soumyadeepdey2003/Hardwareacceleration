#pragma once
#include "ekf/upgraded/ekf_upgraded_types.hpp"
namespace kf::ekf::upgraded {
bool calculate_innovation_covariance(const Covariance& predicted_covariance, const MeasurementJacobian& jacobian, const Matrix3& measurement_R, InnovationCovariance& innovation_covariance) noexcept;
}
