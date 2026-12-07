#pragma once
#include "ekf/upgraded/ekf_upgraded_types.hpp"

namespace kf::ekf::upgraded {

bool predict_measurement(
    const State& predicted,
    Workspace& workspace
);

}
