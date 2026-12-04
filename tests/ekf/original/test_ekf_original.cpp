#include "ekf/original/ekf_original.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

using namespace kf::common;
using namespace kf::ekf::original;

namespace {

int failures = 0;
int passed = 0;

void check(bool condition, const std::string& name)
{
    if (condition) {
        ++passed;
        std::cout << "[PASS] " << name << '\n';
    } else {
        ++failures;
        std::cout << "[FAIL] " << name << '\n';
    }
}

bool finite_state(const EkfState& state)
{
    for (double v : state.value)
        if (!std::isfinite(v))
            return false;

    return true;
}

bool finite_covariance(const EkfCovariance& covariance)
{
    for (double v : covariance.A)
        if (!std::isfinite(v)) return false;

    for (double v : covariance.C)
        if (!std::isfinite(v)) return false;

    for (double v : covariance.D)
        if (!std::isfinite(v)) return false;

    return true;
}

bool symmetric(const EkfMatrix3& matrix, double tolerance = 1e-10)
{
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            if (std::abs(
                matrix[r * 3 + c] -
                matrix[c * 3 + r]) > tolerance)
                return false;

    return true;
}

bool same_track(const EkfTrack& a, const EkfTrack& b)
{
    for (int i = 0; i < 6; ++i)
        if (a.state.value[i] != b.state.value[i])
            return false;

    for (int i = 0; i < 9; ++i) {
        if (a.covariance.A[i] != b.covariance.A[i])
            return false;

        if (a.covariance.C[i] != b.covariance.C[i])
            return false;

        if (a.covariance.D[i] != b.covariance.D[i])
            return false;
    }

    return true;
}

EkfCovariance make_covariance()
{
    EkfCovariance covariance{};

    for (int i = 0; i < 3; ++i) {
        covariance.A[i * 3 + i] = 4.0;
        covariance.D[i * 3 + i] = 1.0;
    }

    return covariance;
}

EkfMeasurement make_measurement(
    const EkfState& state,
    double range_offset = 0.0)
{
    const double x = state.value[0];
    const double y = state.value[1];
    const double z = state.value[2];

    const double rxy = std::sqrt(x * x + y * y);

    EkfMeasurement measurement{};

    measurement.value[0] =
        std::sqrt(x * x + y * y + z * z) + range_offset;

    measurement.value[1] = std::atan2(y, x);
    measurement.value[2] = std::atan2(z, rxy);

    measurement.R[0] = 0.25;
    measurement.R[4] = 0.01;
    measurement.R[8] = 0.01;

    measurement.valid = true;

    return measurement;
}

} // namespace

int main()
{
    std::cout
        << "\n============================================\n"
        << "ORIGINAL EKF VALIDATION\n"
        << "============================================\n";

    EkfState previous{};

    previous.value = {
        10.0, 1.0, 2.0,
        0.2, -0.1, 0.05
    };

    EkfCovariance covariance = make_covariance();

    constexpr double dt = 0.1;
    constexpr double acceleration_noise = 0.2;

    // TEST 1: State prediction.

    EkfState predicted{};

    bool state_ok = predict_state(
        previous, dt, predicted);

    check(state_ok, "Stage 1: State prediction");

    check(
        state_ok &&
        std::abs(predicted.value[0] - 10.02) < 1e-12 &&
        std::abs(predicted.value[1] - 0.99) < 1e-12 &&
        std::abs(predicted.value[2] - 2.005) < 1e-12,
        "Stage 1: Constant-velocity numerical result");

    // TEST 2: Covariance prediction.

    EkfCovariance predicted_covariance{};

    bool covariance_ok = predict_covariance(
        covariance,
        dt,
        acceleration_noise,
        predicted_covariance);

    check(
        covariance_ok && finite_covariance(predicted_covariance),
        "Stage 2: Covariance prediction and finite values");

    check(
        covariance_ok &&
        symmetric(predicted_covariance.A) &&
        symmetric(predicted_covariance.D),
        "Stage 2: Covariance symmetry");

    // TEST 3: Nonlinear measurement prediction.

    EkfWorkspace workspace{};

    bool measurement_prediction_ok =
        predict_measurement(predicted, workspace);

    check(
        measurement_prediction_ok,
        "Stage 3: Nonlinear measurement prediction");

    check(
        measurement_prediction_ok &&
        std::isfinite(workspace.range) &&
        workspace.range > 0.0,
        "Stage 3: Valid predicted range");

    // TEST 4: Measurement Jacobian.

    bool jacobian_ok =
        calculate_measurement_jacobian(predicted, workspace);

    bool jacobian_finite = true;

    for (double value : workspace.H)
        jacobian_finite =
            jacobian_finite && std::isfinite(value);

    check(
        jacobian_ok && jacobian_finite,
        "Stage 4: Measurement Jacobian");

    // TEST 5: Innovation.

    EkfMeasurement measurement =
        make_measurement(predicted, 0.2);

    bool innovation_ok =
        calculate_innovation(measurement, workspace);

    check(
        innovation_ok &&
        std::isfinite(workspace.innovation.value[0]) &&
        std::isfinite(workspace.innovation.value[1]) &&
        std::isfinite(workspace.innovation.value[2]),
        "Stage 5: Innovation calculation");

    // TEST 6: Innovation covariance.

    bool innovation_covariance_ok =
        calculate_innovation_covariance(
            predicted_covariance,
            measurement,
            workspace);

    check(
        innovation_covariance_ok &&
        symmetric(workspace.innovation_covariance.S),
        "Stage 6: Innovation covariance and symmetry");

    // TEST 7: Kalman gain.

    bool gain_ok = calculate_kalman_gain(
        predicted_covariance, workspace);

    bool gain_finite = true;

    for (double value : workspace.gain.K)
        gain_finite =
            gain_finite && std::isfinite(value);

    check(
        gain_ok && gain_finite,
        "Stage 7: Kalman gain");

    // TEST 8: State correction.

    EkfState corrected_state{};

    bool state_correction_ok =
        correct_state(
            predicted,
            workspace,
            corrected_state);

    check(
        state_correction_ok &&
        finite_state(corrected_state),
        "Stage 8: State correction");

    // TEST 9: Joseph covariance correction.

    EkfCovariance corrected_covariance{};

    bool joseph_ok = correct_covariance(
        predicted_covariance,
        measurement,
        workspace,
        corrected_covariance);

    check(
        joseph_ok &&
        finite_covariance(corrected_covariance),
        "Stage 9: Joseph covariance correction");

    check(
        joseph_ok &&
        symmetric(corrected_covariance.A) &&
        symmetric(corrected_covariance.D),
        "Stage 9: Corrected covariance symmetry");

    // TEST 10: New track initialization.

    EkfTrack initialized_track{};

    bool initialization_ok = initialize_track(
        measurement,
        covariance,
        initialized_track);

    check(
        initialization_ok &&
        finite_state(initialized_track.state),
        "Stage 10: New track initialization");

    check(
        initialization_ok &&
        std::abs(initialized_track.state.value[3]) < 1e-12 &&
        std::abs(initialized_track.state.value[4]) < 1e-12 &&
        std::abs(initialized_track.state.value[5]) < 1e-12,
        "Stage 10: Initial velocity is zero");

    // TEST 11: Complete sequential EKF update.

    EkfTrack track{};

    track.state = previous;
    track.covariance = covariance;

    EkfMeasurement sequential_measurement =
        make_measurement(
            EkfState{{
                previous.value[0] + dt * previous.value[3],
                previous.value[1] + dt * previous.value[4],
                previous.value[2] + dt * previous.value[5],
                previous.value[3],
                previous.value[4],
                previous.value[5]
            }},
            0.2);

    bool sequential_ok = original_sequential_step(
        track,
        sequential_measurement,
        dt,
        acceleration_noise);

    check(
        sequential_ok,
        "Complete sequential original EKF update");

    check(
        sequential_ok &&
        finite_state(track.state) &&
        finite_covariance(track.covariance),
        "Sequential update produces finite track");

    // TEST 12: Invalid measurement must not modify track.

    EkfTrack invalid_track{};
    invalid_track.state = previous;
    invalid_track.covariance = covariance;

    const EkfTrack invalid_snapshot = invalid_track;

    EkfMeasurement invalid_measurement =
        sequential_measurement;

    invalid_measurement.valid = false;

    bool invalid_result = original_sequential_step(
        invalid_track,
        invalid_measurement,
        dt,
        acceleration_noise);

    check(
        !invalid_result &&
        same_track(invalid_track, invalid_snapshot),
        "Invalid measurement rejected without modifying track");

    // TEST 13: Invalid geometry.

    EkfTrack geometry_track{};
    geometry_track.state.value = {
        0.0, 0.0, 0.0,
        0.0, 0.0, 0.0
    };

    geometry_track.covariance = covariance;

    const EkfTrack geometry_snapshot = geometry_track;

    bool geometry_result = original_sequential_step(
        geometry_track,
        sequential_measurement,
        dt,
        acceleration_noise);

    check(
        !geometry_result &&
        same_track(geometry_track, geometry_snapshot),
        "Invalid measurement geometry rejected transactionally");

    // TEST 14: Singular innovation covariance.

    EkfCovariance zero_covariance{};

    EkfWorkspace singular_workspace{};

    bool singular_prediction =
        predict_measurement(predicted, singular_workspace);

    bool singular_jacobian =
        calculate_measurement_jacobian(
            predicted, singular_workspace);

    EkfMeasurement singular_measurement{};

    singular_measurement.value =
        sequential_measurement.value;

    singular_measurement.valid = true;

    bool singular_innovation =
        calculate_innovation(
            singular_measurement,
            singular_workspace);

    bool singular_S =
        calculate_innovation_covariance(
            zero_covariance,
            singular_measurement,
            singular_workspace);

    bool singular_gain = false;

    if (singular_prediction &&
        singular_jacobian &&
        singular_innovation &&
        singular_S) {
        singular_gain = calculate_kalman_gain(
            zero_covariance,
            singular_workspace);
    }

    check(
        singular_prediction &&
        singular_jacobian &&
        singular_innovation &&
        singular_S &&
        !singular_gain,
        "Singular innovation covariance rejected");

    // TEST 15: Invalid time interval.

    EkfState unchanged_state = previous;

    bool invalid_dt = predict_state(
        previous,
        -1.0,
        unchanged_state);

    check(
        !invalid_dt &&
        unchanged_state.value == previous.value,
        "Negative time interval rejected transactionally");

    // SUMMARY.

    std::cout
        << "\n============================================\n"
        << "VALIDATION SUMMARY\n"
        << "============================================\n"
        << "Passed: " << passed << '\n'
        << "Failed: " << failures << '\n'
        << "Total : " << passed + failures << '\n';

    if (failures != 0) {
        std::cout << "\nORIGINAL EKF VALIDATION FAILED.\n";
        return EXIT_FAILURE;
    }

    std::cout << "\nORIGINAL EKF VALIDATION PASSED.\n";

    return EXIT_SUCCESS;
}
