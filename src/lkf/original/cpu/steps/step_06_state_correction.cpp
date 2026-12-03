#include "lkf/original/steps/step_06_state_correction.hpp"

namespace kf::lkf::original {

void correct_state(
    const LkfState& predicted,
    const LkfInnovation& innovation,
    const LkfKalmanGain& gain,
    LkfState& corrected)
{
    corrected = predicted;

    for (int r = 0; r < 6; ++r) {
        double correction = 0.0;

        for (int c = 0; c < 3; ++c) {
            correction += gain.K[r * 3 + c] *
                          innovation.value[c];
        }

        corrected.value[r] += correction;
    }
}

} // namespace kf::lkf::original
