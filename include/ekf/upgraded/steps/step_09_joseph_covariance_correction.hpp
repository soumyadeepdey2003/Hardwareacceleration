#pragma once
#include "ekf/upgraded/ekf_upgraded_types.hpp"

namespace kf::ekf::upgraded {

bool correct_covariance(
    const Covariance& predicted,
    const Measurement& measurement,
    Workspace& workspace,
    Covariance& corrected
);

}
