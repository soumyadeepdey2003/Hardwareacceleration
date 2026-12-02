#include "lkf/lkf_original.hpp"

#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>

namespace {

using namespace kf::lkf;

bool close(double a, double b, double tolerance = 1e-9)
{
    return std::abs(a - b) <=
        tolerance * (1.0 + std::max(std::abs(a), std::abs(b)));
}

Track make_track(int seed)
{
    Track track{};

    for (std::size_t i = 0; i < STATE_DIM; ++i) {
        track.x[i] = 0.25 * static_cast<double>(seed + 1)
                   + 0.1 * static_cast<double>(i);
    }

    // Symmetric, diagonally dominant covariance for a stable test.
    for (std::size_t r = 0; r < STATE_DIM; ++r) {
        for (std::size_t c = 0; c < STATE_DIM; ++c) {
            if (r == c) {
                track.P[r * STATE_DIM + c] =
                    2.0 + 0.2 * static_cast<double>(r);
            } else {
                track.P[r * STATE_DIM + c] =
                    0.002 * static_cast<double>(1 + r + c);
            }
        }
    }

    return track;
}

bool compare_tracks(const Track& a, const Track& b)
{
    for (std::size_t i = 0; i < STATE_DIM; ++i) {
        if (!close(a.x[i], b.x[i])) {
            std::cerr << "State mismatch at index " << i
                      << ": sequential=" << a.x[i]
                      << ", parallel=" << b.x[i] << '\n';
            return false;
        }
    }

    for (std::size_t i = 0; i < STATE_DIM * STATE_DIM; ++i) {
        if (!close(a.P[i], b.P[i])) {
            std::cerr << "Covariance mismatch at index " << i
                      << ": sequential=" << a.P[i]
                      << ", parallel=" << b.P[i] << '\n';
            return false;
        }
    }

    return true;
}

bool test_matched_measurement()
{
    Parameters parameters;
    parameters.dt = 0.05;
    parameters.acceleration_variance = 0.2;

    parameters.R = {
        0.5, 0.02, 0.01,
        0.02, 0.6, 0.03,
        0.01, 0.03, 0.7
    };

    Measurement measurement;
    measurement.valid = true;
    measurement.z = {1.2, 1.7, 2.1};

    Track sequential = make_track(0);
    Track parallel = sequential;

    if (!original_sequential_step(sequential, measurement, parameters)) {
        std::cerr << "Sequential matched-measurement update failed.\n";
        return false;
    }

    if (!original_parallel_step(parallel, measurement, parameters, 4)) {
        std::cerr << "Parallel matched-measurement update failed.\n";
        return false;
    }

    return compare_tracks(sequential, parallel);
}

bool test_missing_measurement()
{
    Parameters parameters;
    parameters.dt = 0.1;
    parameters.acceleration_variance = 0.4;

    Measurement measurement;
    measurement.valid = false;

    Track sequential = make_track(1);
    Track parallel = sequential;

    if (!original_sequential_step(sequential, measurement, parameters)) {
        std::cerr << "Sequential prediction-only update failed.\n";
        return false;
    }

    if (!original_parallel_step(parallel, measurement, parameters, 4)) {
        std::cerr << "Parallel prediction-only update failed.\n";
        return false;
    }

    return compare_tracks(sequential, parallel);
}

bool test_multiple_initial_conditions()
{
    Parameters parameters;
    parameters.dt = 0.025;
    parameters.acceleration_variance = 0.05;

    Measurement measurement;
    measurement.valid = true;
    measurement.z = {-1.0, 0.5, 3.0};

    for (int seed = 0; seed < 5; ++seed) {
        Track sequential = make_track(seed);
        Track parallel = sequential;

        if (!original_sequential_step(
                sequential, measurement, parameters)) {
            return false;
        }

        if (!original_parallel_step(
                parallel, measurement, parameters, 4)) {
            return false;
        }

        if (!compare_tracks(sequential, parallel)) {
            return false;
        }
    }

    return true;
}

} // namespace

int main()
{
    std::cout << std::setprecision(15);
    std::cout << "===== ORIGINAL LKF NUMERICAL VALIDATION =====\n";

    if (!test_matched_measurement()) {
        std::cerr << "[FAILED] Matched measurement test\n";
        return EXIT_FAILURE;
    }
    std::cout << "[PASSED] Matched measurement test\n";

    if (!test_missing_measurement()) {
        std::cerr << "[FAILED] Missing measurement test\n";
        return EXIT_FAILURE;
    }
    std::cout << "[PASSED] Missing measurement test\n";

    if (!test_multiple_initial_conditions()) {
        std::cerr << "[FAILED] Multiple initial conditions test\n";
        return EXIT_FAILURE;
    }
    std::cout << "[PASSED] Multiple initial conditions test\n";

    std::cout << "\nAll original LKF validation tests passed.\n";
    return EXIT_SUCCESS;
}