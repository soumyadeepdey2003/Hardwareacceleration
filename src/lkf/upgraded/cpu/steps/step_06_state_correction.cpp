#include "lkf/upgraded/steps/step_06_state_correction.hpp"

namespace kf::lkf::upgraded {

void correct_state(
    const LkfState& predicted,
    const LkfInnovation& innovation,
    const LkfKalmanGain& gain,
    LkfState& corrected)
{
    LkfState result{};

    const double yx = innovation.value[0];
    const double yy = innovation.value[1];
    const double yz = innovation.value[2];

    for (int row = 0; row < 6; ++row) {

        const int i = row * 3;

        result.value[row] =
            predicted.value[row] +
            gain.K[i] * yx +
            gain.K[i + 1] * yy +
            gain.K[i + 2] * yz;
    }

    corrected = result;
}

}
