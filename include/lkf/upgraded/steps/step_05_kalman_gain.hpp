#pragma once
#include "../lkf_upgraded_types.hpp"
namespace kf::lkf::upgraded {
bool calculate_kalman_gain(const Covariance&, const InnovationCovariance&, KalmanGain&);
}
