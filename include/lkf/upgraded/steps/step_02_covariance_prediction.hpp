#pragma once
#include "../lkf_upgraded_types.hpp"
namespace kf::lkf::upgraded {
void predict_covariance(const Covariance&, double, double, Covariance&);
}
