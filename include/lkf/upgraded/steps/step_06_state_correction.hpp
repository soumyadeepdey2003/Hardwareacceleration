#pragma once
#include "../lkf_upgraded_types.hpp"
namespace kf::lkf::upgraded {
void correct_state(const State&, const Innovation&, const KalmanGain&, State&);
}
