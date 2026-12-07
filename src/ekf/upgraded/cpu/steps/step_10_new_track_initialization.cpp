#include "ekf/upgraded/steps/step_10_new_track_initialization.hpp"
#include <cmath>
namespace kf::ekf::upgraded {
bool initialize_new_track(const Measurement& m, const InitializationParameters& params, State& s, Covariance& p) noexcept {
    if (!m.valid) return false;
    const double r = m.value[0], az = m.value[1], el = m.value[2];
    if (!std::isfinite(r) || !std::isfinite(az) || !std::isfinite(el) || r <= 0.0) return false;
    const double cos_el = std::cos(el);
    s.value = {r * cos_el * std::cos(az), r * cos_el * std::sin(az), r * std::sin(el), 0.0, 0.0, 0.0};
    for (double v : s.value) if (!std::isfinite(v)) return false;
    p = params.initial_covariance;
    for (int i = 0; i < 9; ++i)
        if (!std::isfinite(p.A[i]) || !std::isfinite(p.C[i]) || !std::isfinite(p.D[i])) return false;
    return true;
}
}
