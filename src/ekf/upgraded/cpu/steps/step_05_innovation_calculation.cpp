#include "ekf/upgraded/steps/step_05_innovation_calculation.hpp"
#include <cmath>
namespace kf::ekf::upgraded {
bool calculate_innovation(const Measurement& m, const PredictedMeasurement& p, Innovation& y) noexcept {
    if (!m.valid) return false;
    for (int i = 0; i < 3; ++i) {
        if (!std::isfinite(m.value[i]) || !std::isfinite(p.value[i])) return false;
        y.value[i] = m.value[i] - p.value[i];
    }
    constexpr double TWO_PI = 6.283185307179586476925286766559;
    y.value[1] = std::remainder(y.value[1], TWO_PI);
    for (double v : y.value) if (!std::isfinite(v)) return false;
    return true;
}
}
