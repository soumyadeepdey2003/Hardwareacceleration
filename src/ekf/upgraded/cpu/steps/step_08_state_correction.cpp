#include "ekf/upgraded/steps/step_08_state_correction.hpp"
#include <cmath>
namespace kf::ekf::upgraded {
bool correct_state(const State& xp, const KalmanGain& gain, const Innovation& y, State& xc) noexcept {
    for (int r = 0; r < 6; ++r) {
        const double val = xp.value[r]
                         + gain.K[3 * r + 0] * y.value[0]
                         + gain.K[3 * r + 1] * y.value[1]
                         + gain.K[3 * r + 2] * y.value[2];
        if (!std::isfinite(val)) return false;
        xc.value[r] = val;
    }
    return true;
}
}
