#pragma once
#include "../lkf_upgraded_types.hpp"
namespace kf::lkf::upgraded {
void calculate_innovation(const State&, const Measurement&, Innovation&);
}
