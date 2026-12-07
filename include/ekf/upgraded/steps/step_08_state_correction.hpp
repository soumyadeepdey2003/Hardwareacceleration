#pragma once
#include "ekf/upgraded/ekf_upgraded_types.hpp"

namespace kf::ekf::upgraded {

bool correct_state(
    const State& predicted,
    Workspace& workspace,
    State& corrected
);

}
