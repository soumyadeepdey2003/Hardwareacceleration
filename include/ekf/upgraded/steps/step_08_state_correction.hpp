#pragma once

#include "ekf/ekf_types.hpp"

namespace kf::ekf::upgraded {

void correct_state(
    const EkfState& predicted_state,
    const EkfKalmanGain& gain,
    const EkfInnovation& innovation,
    EkfState& corrected_state
);

}
