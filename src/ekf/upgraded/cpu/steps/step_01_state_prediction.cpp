#include "ekf/upgraded/steps/step_01_state_prediction.hpp"
#include <cmath>
namespace kf::ekf::upgraded {
bool predict_state(const State& in, double dt, State& out) noexcept {
    if (!std::isfinite(dt) || dt < 0.0) return false;
    for (double v : in.value) if (!std::isfinite(v)) return false;
    out.value[0] = in.value[0] + dt * in.value[3];
    out.value[1] = in.value[1] + dt * in.value[4];
    out.value[2] = in.value[2] + dt * in.value[5];
    out.value[3] = in.value[3];
    out.value[4] = in.value[4];
    out.value[5] = in.value[5];
    for (double v : out.value) if (!std::isfinite(v)) return false;
    return true;
}
}
