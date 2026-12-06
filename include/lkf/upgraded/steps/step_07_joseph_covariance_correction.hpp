#pragma once
#include "../lkf_upgraded_types.hpp"
namespace kf::lkf::upgraded {
void correct_covariance(const Covariance&, const Measurement&, const KalmanGain&, Covariance&);
}
