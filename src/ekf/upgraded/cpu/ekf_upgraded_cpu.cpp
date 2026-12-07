#include "ekf/upgraded/ekf_upgraded.hpp"
#include <cmath>

namespace kf::ekf::upgraded {

bool update(const Track& input, const Measurement& measurement, const Parameters& params, Track& output) noexcept {
    if (!std::isfinite(params.dt) || params.dt < 0.0 ||
        !std::isfinite(params.acceleration_noise_std) || params.acceleration_noise_std < 0.0)
        return false;

    State xp{};
    Covariance pp{};
    if (!predict_state(input.state, params.dt, xp)) return false;
    if (!predict_covariance(input.covariance, params.dt, params.acceleration_noise_std, pp)) return false;

    if (!measurement.valid) {
        output.state = xp;
        output.covariance = pp;
        return true;
    }

    PredictedMeasurement zp{};
    double qxy = 0.0, rxy = 0.0, range = 0.0;
    if (!predict_measurement(xp, zp, &qxy, &rxy, &range)) return false;

    MeasurementJacobian H{};
    if (!compute_measurement_jacobian(xp, rxy, range, H)) return false;

    Innovation y{};
    if (!calculate_innovation(measurement, zp, y)) return false;

    InnovationCovariance S{};
    if (!calculate_innovation_covariance(pp, H, measurement.R, S)) return false;

    KalmanGain K{};
    if (!calculate_kalman_gain(pp, H, S, K)) return false;

    State xc{};
    if (!correct_state(xp, K, y, xc)) return false;

    Covariance pc{};
    if (!correct_covariance_joseph(pp, K, H, measurement.R, pc)) return false;

    output.state = xc;
    output.covariance = pc;
    return true;
}

} // namespace kf::ekf::upgraded
