#pragma once
#include "../lkf_upgraded_types.hpp"
namespace kf::lkf::upgraded {
void calculate_innovation_covariance(const Covariance&, const Measurement&, InnovationCovariance&);
}
