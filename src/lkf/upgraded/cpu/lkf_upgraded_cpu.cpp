#include "lkf/upgraded/lkf_upgraded.hpp"

#include <cmath>
#include <cstddef>

namespace kf::lkf::upgraded {
namespace {

template <std::size_t N>
bool finite_array(const std::array<double,N>& values)
{
    for (double value : values) {
        if (!std::isfinite(value))
            return false;
    }

    return true;
}

bool finite_state(const LkfState& state)
{
    return finite_array(state.value);
}

bool finite_covariance(const LkfCovariance& covariance)
{
    return finite_array(covariance.A) &&
           finite_array(covariance.C) &&
           finite_array(covariance.D);
}

bool finite_measurement(const LkfMeasurement& measurement)
{
    return finite_array(measurement.position) &&
           finite_array(measurement.R);
}

}

bool upgraded_lkf_step(
    const LkfState& previous_state,
    const LkfCovariance& previous_covariance,
    const LkfMeasurement& measurement,
    double dt,
    double acceleration_variance,
    LkfState& corrected_state,
    LkfCovariance& corrected_covariance)
{
    // Input validation.

    if (!finite_state(previous_state) ||
        !finite_covariance(previous_covariance) ||
        !finite_measurement(measurement) ||
        !std::isfinite(dt) ||
        !std::isfinite(acceleration_variance) ||
        dt < 0.0 ||
        acceleration_variance < 0.0) {
        return false;
    }

    // All intermediate data remains local until success.

    LkfState predicted_state{};
    LkfCovariance predicted_covariance{};

    LkfInnovation innovation{};
    LkfInnovationCovariance innovation_covariance{};

    LkfKalmanGain gain{};

    LkfState state_result{};
    LkfCovariance covariance_result{};

    // Stage 1: State prediction.

    predict_state(
        previous_state,
        dt,
        predicted_state
    );

    if (!finite_state(predicted_state))
        return false;

    // Stage 2: Covariance prediction.

    predict_covariance(
        previous_covariance,
        dt,
        acceleration_variance,
        predicted_covariance
    );

    if (!finite_covariance(predicted_covariance))
        return false;

    // Stage 3: Innovation.

    calculate_innovation(
        predicted_state,
        measurement,
        innovation
    );

    if (!finite_array(innovation.value))
        return false;

    // Stage 4: Innovation covariance.

    calculate_innovation_covariance(
        predicted_covariance,
        measurement,
        innovation_covariance
    );

    if (!finite_array(innovation_covariance.S))
        return false;

    // Stage 5: Kalman gain.

    if (!calculate_kalman_gain(
            predicted_covariance,
            innovation_covariance,
            gain)) {
        return false;
    }

    if (!finite_array(gain.K))
        return false;

    // Stage 6: State correction.

    correct_state(
        predicted_state,
        innovation,
        gain,
        state_result
    );

    if (!finite_state(state_result))
        return false;

    // Stage 7: Joseph covariance correction.

    correct_covariance(
        predicted_covariance,
        measurement,
        gain,
        covariance_result
    );

    if (!finite_covariance(covariance_result))
        return false;

    // Commit only after all stages succeed.

    corrected_state = state_result;
    corrected_covariance = covariance_result;

    return true;
}

}
