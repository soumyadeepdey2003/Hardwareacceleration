#include "lkf/original/lkf_original.hpp"

#include <array>
#include <cmath>

namespace kf::lkf::original {
namespace {

template <std::size_t N>
bool finite_array(const std::array<double,N>& values) noexcept
{
    for (double value : values) {
        if (!std::isfinite(value)) {
            return false;
        }
    }
    return true;
}

bool finite_state(const LkfState& state) noexcept
{
    return finite_array(state.value);
}

bool finite_covariance(const LkfCovariance& covariance) noexcept
{
    return finite_array(covariance.A) &&
           finite_array(covariance.C) &&
           finite_array(covariance.D);
}

bool finite_measurement(const LkfMeasurement& measurement) noexcept
{
    return finite_array(measurement.position) &&
           finite_array(measurement.R);
}

} // namespace

bool original_lkf_step(
    const LkfState& previous_state,
    const LkfCovariance& previous_covariance,
    const LkfMeasurement& measurement,
    double dt,
    double acceleration_variance,
    LkfState& corrected_state,
    LkfCovariance& corrected_covariance)
{
    // --------------------------------------------------
    // Validate inputs
    // --------------------------------------------------

    if (!finite_state(previous_state) ||
        !finite_covariance(previous_covariance) ||
        !finite_measurement(measurement) ||
        !std::isfinite(dt) ||
        !std::isfinite(acceleration_variance) ||
        dt < 0.0 ||
        acceleration_variance < 0.0) {
        return false;
    }

    // All intermediate values remain local.
    // Caller outputs are not modified on failure.

    LkfState predicted_state{};
    LkfCovariance predicted_covariance{};

    LkfInnovation innovation{};
    LkfInnovationCovariance innovation_covariance{};
    LkfKalmanGain gain{};

    LkfState state_result{};
    LkfCovariance covariance_result{};

    // --------------------------------------------------
    // STAGE 1: State prediction
    // --------------------------------------------------

    predict_state(
        previous_state,
        dt,
        predicted_state
    );

    if (!finite_state(predicted_state)) {
        return false;
    }

    // --------------------------------------------------
    // STAGE 2: Covariance prediction
    // P(-) = F P(+) F^T + Q
    // --------------------------------------------------

    predict_covariance(
        previous_covariance,
        dt,
        acceleration_variance,
        predicted_covariance
    );

    if (!finite_covariance(predicted_covariance)) {
        return false;
    }

    // --------------------------------------------------
    // STAGE 3: Innovation calculation
    // y = z - H x(-)
    // --------------------------------------------------

    calculate_innovation(
        predicted_state,
        measurement,
        innovation
    );

    if (!finite_array(innovation.value)) {
        return false;
    }

    // --------------------------------------------------
    // STAGE 4: Innovation covariance
    // S = H P(-) H^T + R
    // --------------------------------------------------

    calculate_innovation_covariance(
        predicted_covariance,
        measurement,
        innovation_covariance
    );

    if (!finite_array(innovation_covariance.S)) {
        return false;
    }

    // --------------------------------------------------
    // STAGE 5: Kalman gain
    // K = P(-) H^T S^-1
    // --------------------------------------------------

    if (!calculate_kalman_gain(
            predicted_covariance,
            innovation_covariance,
            gain)) {
        return false;
    }

    if (!finite_array(gain.K)) {
        return false;
    }

    // --------------------------------------------------
    // STAGE 6: State correction
    // x(+) = x(-) + K y
    // --------------------------------------------------

    correct_state(
        predicted_state,
        innovation,
        gain,
        state_result
    );

    if (!finite_state(state_result)) {
        return false;
    }

    // --------------------------------------------------
    // STAGE 7: Joseph covariance correction
    //
    // P(+) = (I-KH)P(-)(I-KH)^T + KRK^T
    // --------------------------------------------------

    correct_covariance(
        predicted_covariance,
        measurement,
        gain,
        covariance_result
    );

    if (!finite_covariance(covariance_result)) {
        return false;
    }

    // --------------------------------------------------
    // Commit the complete result only after success
    // --------------------------------------------------

    corrected_state = state_result;
    corrected_covariance = covariance_result;

    return true;
}

} // namespace kf::lkf::original
