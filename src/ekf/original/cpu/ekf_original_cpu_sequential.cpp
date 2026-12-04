#include "ekf/original/ekf_original.hpp"

namespace kf::ekf::original {

bool original_sequential_step(
    EkfTrack& track,
    const EkfMeasurement& measurement,
    double dt,
    double acceleration_noise_std)
{
    if (!measurement.valid)
        return false;

    // Work on local copies so a failed stage cannot partially
    // modify the caller's track.
    EkfState predicted_state{};
    EkfCovariance predicted_covariance{};
    EkfWorkspace workspace{};

    if (!predict_state(track.state, dt, predicted_state))
        return false;

    if (!predict_covariance(
            track.covariance,
            dt,
            acceleration_noise_std,
            predicted_covariance))
        return false;

    if (!predict_measurement(predicted_state, workspace))
        return false;

    if (!calculate_measurement_jacobian(
            predicted_state, workspace))
        return false;

    if (!calculate_innovation(measurement, workspace))
        return false;

    if (!calculate_innovation_covariance(
            predicted_covariance, measurement, workspace))
        return false;

    if (!calculate_kalman_gain(
            predicted_covariance, workspace))
        return false;

    EkfState corrected_state{};
    EkfCovariance corrected_covariance{};

    if (!correct_state(
            predicted_state, workspace, corrected_state))
        return false;

    if (!correct_covariance(
            predicted_covariance,
            measurement,
            workspace,
            corrected_covariance))
        return false;

    track.state = corrected_state;
    track.covariance = corrected_covariance;
    return true;
}

} // namespace kf::ekf::original
