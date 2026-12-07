#include "ekf/upgraded/ekf_upgraded.hpp"
#include <cmath>

namespace kf::ekf::upgraded {

bool correct_state(
    const EkfState& predicted,
    EkfWorkspace& workspace,
    EkfState& corrected)
{
    EkfState result = predicted;

    for (int i = 0; i < 6; ++i) {
        double correction = 0.0;

        for (int j = 0; j < 3; ++j) {
            correction +=
                workspace.gain.K[i * 3 + j] *
                workspace.innovation.value[j];
        }

        result.value[i] += correction;

        if (!std::isfinite(result.value[i]))
            return false;
    }

    corrected = result;
    return true;
}

} // namespace kf::ekf::upgraded
