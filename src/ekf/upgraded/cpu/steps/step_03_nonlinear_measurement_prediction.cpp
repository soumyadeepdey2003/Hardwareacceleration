#include "ekf/upgraded/steps/step_03_nonlinear_measurement_prediction.hpp"
#include <cmath>
namespace kf::ekf::upgraded {
bool predict_measurement(const State& s, PredictedMeasurement& z, double* out_qxy, double* out_rxy, double* out_range) noexcept {
    const double x = s.value[0], y = s.value[1], zv = s.value[2];
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(zv)) return false;
    const double qxy = x * x + y * y;
    if (!(qxy > 0.0) || !std::isfinite(qxy)) return false;
    const double rxy = std::sqrt(qxy);
    const double range = std::sqrt(qxy + zv * zv);
    if (!(rxy > 0.0) || !(range > 0.0) || !std::isfinite(range)) return false;
    const double az = std::atan2(y, x);
    const double el = std::atan2(zv, rxy);
    if (!std::isfinite(az) || !std::isfinite(el)) return false;
    z.value = {range, az, el};
    if (out_qxy) *out_qxy = qxy;
    if (out_rxy) *out_rxy = rxy;
    if (out_range) *out_range = range;
    return true;
}
}
