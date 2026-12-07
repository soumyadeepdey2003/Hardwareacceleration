#pragma once
#include "ekf/upgraded/ekf_upgraded_types.hpp"

namespace kf::ekf::upgraded {

bool calculate_measurement_jacobian(
    const State& predicted,
    Workspace& workspace
);

}
