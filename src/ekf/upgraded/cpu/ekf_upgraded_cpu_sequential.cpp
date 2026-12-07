#include "ekf/upgraded/ekf_upgraded.hpp"

namespace kf::ekf::upgraded {

bool upgraded_sequential_step(
    EkfTrack& track,
    const EkfMeasurement& measurement,
    double dt,
    double acceleration_noise_std)
{
    if (!measurement.valid)
        return false;

    EkfState predicted_state{};
    EkfCovariance predicted_covariance{};
    EkfCovariance corrected_covariance{};
    EkfState corrected_state{};

    EkfWorkspace workspace{};

    // Stage 1: State prediction.
    if (!predict_state(
            track.state,
            dt,
            predicted_state))
        return false;

    // Stage 2: Covariance prediction.
    if (!predict_covariance(
            track.covariance,
            dt,
            acceleration_noise_std,
            predicted_covariance))
        return false;

    // Stage 3: Nonlinear measurement prediction.
    if (!predict_measurement(
            predicted_state,
            workspace))
        return false;

    // Stage 4: Measurement Jacobian.
    if (!calculate_measurement_jacobian(
            predicted_state,
            workspace))
        return false;

    // Stage 5: Innovation calculation.
    if (!calculate_innovation(
            measurement,
            workspace))
        return false;

    // Stage 6: Innovation covariance.
    if (!calculate_innovation_covariance(
            predicted_covariance,
            measurement,
            workspace))
        return false;

    // Stage 7: Kalman gain.
    if (!calculate_kalman_gain(
            predicted_covariance,
            workspace))
        return false;

    // Stage 8: State correction.
    if (!correct_state(
            predicted_state,
            workspace,
            corrected_state))
        return false;

    // Stage 9: Joseph covariance correction.
    if (!correct_covariance(
            predicted_covariance,
            measurement,
            workspace,
            corrected_covariance))
        return false;

    // Commit only after all stages succeed.
    track.state = corrected_state;
    track.covariance = corrected_covariance;

    return true;
}

}
