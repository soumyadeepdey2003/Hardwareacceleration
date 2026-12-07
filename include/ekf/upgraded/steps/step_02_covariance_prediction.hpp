#pragma once
#include "ekf/upgraded/ekf_upgraded_types.hpp"
namespace kf::ekf::upgraded {
bool predict_covariance(const Covariance& input_covariance, double dt, double acceleration_noise_std, Covariance& predicted_covariance) noexcept;
}
