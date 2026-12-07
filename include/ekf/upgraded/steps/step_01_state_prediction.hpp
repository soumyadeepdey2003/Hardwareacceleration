#pragma once
#include "ekf/upgraded/ekf_upgraded_types.hpp"

namespace kf::ekf::upgraded {

bool predict_state(
    const State& previous,
    double dt,
    State& predicted
);

}
