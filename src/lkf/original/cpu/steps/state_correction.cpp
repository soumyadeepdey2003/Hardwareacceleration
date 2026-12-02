#include "common/lkf_types.hpp"

namespace kf::lkf::original {

void correct_state(
    const LkfState& predicted,
    const LkfInnovation& innovation,
    const LkfKalmanGain& gain,
    LkfState& corrected
) {
    for (int row = 0; row < 6; ++row) {
        const double term0 =
            gain.K[row * 3] * innovation.value[0];

        const double term1 =
            gain.K[row * 3 + 1] * innovation.value[1];

        const double term2 =
            gain.K[row * 3 + 2] * innovation.value[2];

        const double sum01 = term0 + term1;
        const double sum012 = sum01 + term2;

        corrected.value[row] =
            predicted.value[row] + sum012;
    }
}

} // namespace kf::lkf::original
