#include "lkf/lkf_original.hpp"
#include "reference/lkf_original_reference.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>

namespace {

using namespace kf::lkf;

bool close_value(double a, double b, double tolerance = 2e-8)
{
    return std::abs(a - b) <=
        tolerance * (1.0 + std::max(std::abs(a), std::abs(b)));
}

bool compare_tracks(
    const Track& actual,
    const Track& expected,
    const char* label,
    int test_id)
{
    for (std::size_t i = 0; i < STATE_DIM; ++i) {
        if (!close_value(actual.x[i], expected.x[i])) {
            std::cerr << "[MISMATCH] " << label
                      << " test=" << test_id
                      << " state[" << i << "] actual="
                      << actual.x[i] << " reference="
                      << expected.x[i] << '\n';
            return false;
        }
    }

    for (std::size_t i = 0; i < STATE_DIM * STATE_DIM; ++i) {
        if (!close_value(actual.P[i], expected.P[i])) {
            std::cerr << "[MISMATCH] " << label
                      << " test=" << test_id
                      << " P[" << i << "] actual="
                      << actual.P[i] << " reference="
                      << expected.P[i] << '\n';
            return false;
        }
    }

    return true;
}

template <std::size_t N>
std::array<double, N * N> make_spd(
    std::mt19937_64& generator,
    double diagonal_min,
    double diagonal_max)
{
    std::uniform_real_distribution<double> diagonal(
        diagonal_min, diagonal_max
    );
    std::uniform_real_distribution<double> off_diagonal(
        -0.12, 0.12
    );

    std::array<double, N * N> lower{};

    for (std::size_t row = 0; row < N; ++row) {
        for (std::size_t col = 0; col <= row; ++col) {
            lower[row * N + col] =
                (row == col) ? diagonal(generator)
                             : off_diagonal(generator);
        }
    }

    std::array<double, N * N> result{};

    // Construct P = L*L^T, guaranteeing positive definiteness.
    for (std::size_t row = 0; row < N; ++row) {
        for (std::size_t col = 0; col < N; ++col) {
            for (std::size_t k = 0; k < N; ++k) {
                result[row * N + col] +=
                    lower[row * N + k] * lower[col * N + k];
            }
        }
    }

    return result;
}

Track make_random_track(std::mt19937_64& generator)
{
    Track track{};

    std::uniform_real_distribution<double> state_distribution(-20.0, 20.0);

    for (double& value : track.x) {
        value = state_distribution(generator);
    }

    track.P = make_spd<STATE_DIM>(generator, 0.7, 2.0);
    return track;
}

Parameters make_random_parameters(std::mt19937_64& generator)
{
    Parameters parameters{};

    std::uniform_real_distribution<double> dt_distribution(0.001, 0.2);
    std::uniform_real_distribution<double> noise_distribution(0.01, 1.2);

    parameters.dt = dt_distribution(generator);
    parameters.acceleration_variance = noise_distribution(generator);
    parameters.R = make_spd<MEAS_DIM>(generator, 0.4, 1.5);

    return parameters;
}

Measurement make_random_measurement(std::mt19937_64& generator)
{
    Measurement measurement{};

    std::uniform_real_distribution<double> z_distribution(-30.0, 30.0);

    measurement.valid = true;

    for (double& value : measurement.z) {
        value = z_distribution(generator);
    }

    return measurement;
}

bool covariance_is_symmetric(const Track& track, int test_id)
{
    for (std::size_t row = 0; row < STATE_DIM; ++row) {
        for (std::size_t col = row + 1; col < STATE_DIM; ++col) {
            const double a = track.P[row * STATE_DIM + col];
            const double b = track.P[col * STATE_DIM + row];

            if (!close_value(a, b, 5e-8)) {
                std::cerr << "[SYMMETRY FAILURE] test=" << test_id
                          << " row=" << row << " col=" << col
                          << " upper=" << a << " lower=" << b << '\n';
                return false;
            }
        }
    }

    return true;
}

bool all_finite(const Track& track)
{
    for (double value : track.x) {
        if (!std::isfinite(value)) return false;
    }

    for (double value : track.P) {
        if (!std::isfinite(value)) return false;
    }

    return true;
}

bool test_randomized_reference_agreement()
{
    std::mt19937_64 generator(0x4C4B46454B46554FULL);

    constexpr int TEST_COUNT = 100;

    for (int test_id = 0; test_id < TEST_COUNT; ++test_id) {
        Track initial = make_random_track(generator);
        Parameters parameters = make_random_parameters(generator);
        Measurement measurement = make_random_measurement(generator);

        // Include prediction-only cases in the same deterministic test set.
        if ((test_id % 5) == 0) {
            measurement.valid = false;
        }

        Track reference_track = initial;
        Track sequential_track = initial;
        Track parallel_track = initial;

        const bool reference_ok =
            kf::lkf::reference::reference_step(
                reference_track, measurement, parameters
            );

        const bool sequential_ok =
            original_sequential_step(
                sequential_track, measurement, parameters
            );

        const bool parallel_ok =
            original_parallel_step(
                parallel_track, measurement, parameters, 4
            );

        if (!reference_ok || !sequential_ok || !parallel_ok) {
            std::cerr << "[FAILED] Unexpected update failure in randomized "
                      << "test " << test_id
                      << " reference=" << reference_ok
                      << " sequential=" << sequential_ok
                      << " parallel=" << parallel_ok << '\n';
            return false;
        }

        if (!compare_tracks(
                sequential_track, reference_track,
                "sequential-vs-reference", test_id)) {
            return false;
        }

        if (!compare_tracks(
                parallel_track, reference_track,
                "parallel-vs-reference", test_id)) {
            return false;
        }

        if (!all_finite(sequential_track) ||
            !all_finite(parallel_track)) {
            std::cerr << "[FAILED] Non-finite result in test "
                      << test_id << '\n';
            return false;
        }

        if (!covariance_is_symmetric(sequential_track, test_id) ||
            !covariance_is_symmetric(parallel_track, test_id)) {
            return false;
        }
    }

    std::cout << "[PASSED] 100 deterministic full-matrix reference cases\n";
    std::cout << "[PASSED] Sequential and operation-DAG numerical agreement\n";
    std::cout << "[PASSED] Prediction-only cases included\n";
    std::cout << "[PASSED] Finite-result and covariance-symmetry checks\n";

    return true;
}

bool unchanged(const Track& a, const Track& b)
{
    for (std::size_t i = 0; i < STATE_DIM; ++i) {
        if (a.x[i] != b.x[i]) return false;
    }

    for (std::size_t i = 0; i < STATE_DIM * STATE_DIM; ++i) {
        if (a.P[i] != b.P[i]) return false;
    }

    return true;
}

bool test_failure_atomicity()
{
    Parameters parameters{};
    parameters.dt = 0.05;
    parameters.acceleration_variance = 0.2;

    Measurement measurement{};
    measurement.valid = true;
    measurement.z = {1.0, 2.0, 3.0};

    Track initial{};
    initial.x = {1.0, 2.0, 3.0, 0.1, 0.2, 0.3};
    initial.P = make_spd<STATE_DIM>(
        *new std::mt19937_64(0xABCDEFULL), 1.0, 2.0
    );

    // Invalid negative dt must not partially modify either track.
    {
        Parameters bad = parameters;
        bad.dt = -0.1;

        Track sequential = initial;
        Track parallel = initial;

        const bool seq_ok = original_sequential_step(
            sequential, measurement, bad
        );
        const bool par_ok = original_parallel_step(
            parallel, measurement, bad, 3
        );

        if (seq_ok || par_ok ||
            !unchanged(sequential, initial) ||
            !unchanged(parallel, initial)) {
            std::cerr << "[FAILED] Negative-dt failure atomicity\n";
            return false;
        }
    }

    // A non-finite measurement must be rejected without committing.
    {
        Measurement bad = measurement;
        bad.z[1] = std::numeric_limits<double>::quiet_NaN();

        Track sequential = initial;
        Track parallel = initial;

        const bool seq_ok = original_sequential_step(
            sequential, bad, parameters
        );
        const bool par_ok = original_parallel_step(
            parallel, bad, parameters, 3
        );

        if (seq_ok || par_ok ||
            !unchanged(sequential, initial) ||
            !unchanged(parallel, initial)) {
            std::cerr << "[FAILED] Non-finite measurement atomicity\n";
            return false;
        }
    }

    // Zero P and zero R produce singular S when dt and process noise are zero.
    {
        Track zero_track{};
        Parameters singular_parameters{};
        singular_parameters.dt = 0.0;
        singular_parameters.acceleration_variance = 0.0;
        singular_parameters.R.fill(0.0);

        Measurement zero_measurement{};
        zero_measurement.valid = true;
        zero_measurement.z = {0.0, 0.0, 0.0};

        Track sequential = zero_track;
        Track parallel = zero_track;

        const bool seq_ok = original_sequential_step(
            sequential, zero_measurement, singular_parameters
        );
        const bool par_ok = original_parallel_step(
            parallel, zero_measurement, singular_parameters, 3
        );

        if (seq_ok || par_ok ||
            !unchanged(sequential, zero_track) ||
            !unchanged(parallel, zero_track)) {
            std::cerr << "[FAILED] Singular innovation atomicity\n";
            return false;
        }
    }

    std::cout << "[PASSED] Invalid-parameter failure atomicity\n";
    std::cout << "[PASSED] Non-finite-measurement failure atomicity\n";
    std::cout << "[PASSED] Singular-innovation failure atomicity\n";

    return true;
}

} // namespace

int main()
{
    std::cout << "===== ORIGINAL LKF INDEPENDENT REFERENCE TEST =====\n";

    if (!test_randomized_reference_agreement()) {
        return EXIT_FAILURE;
    }

    if (!test_failure_atomicity()) {
        return EXIT_FAILURE;
    }

    std::cout << "\nALL INDEPENDENT REFERENCE TESTS PASSED\n";
    return EXIT_SUCCESS;
}