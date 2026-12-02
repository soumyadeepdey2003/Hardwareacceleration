#include "lkf/lkf_original.hpp"

#include <cstdlib>
#include <iostream>
#include <limits>

namespace {

using namespace kf::lkf;

bool unchanged(const Track& a, const Track& b)
{
    return a.x == b.x && a.P == b.P;
}

bool test_singular_innovation_is_transactional()
{
    Track initial{};

    Parameters parameters;
    parameters.dt = 0.0;
    parameters.acceleration_variance = 0.0;
    parameters.R.fill(0.0);

    Measurement measurement;
    measurement.valid = true;
    measurement.z = {1.0, -2.0, 3.0};

    Track sequential = initial;
    Track parallel = initial;

    if (original_sequential_step(sequential, measurement, parameters)) {
        return false;
    }

    if (original_parallel_step(parallel, measurement, parameters, 2)) {
        return false;
    }

    return unchanged(sequential, initial) &&
           unchanged(parallel, initial);
}

bool test_invalid_parameters_do_not_mutate()
{
    Track initial{};
    initial.x = {1, 2, 3, 4, 5, 6};

    for (std::size_t i = 0; i < STATE_DIM; ++i) {
        initial.P[i * STATE_DIM + i] =
            1.0 + static_cast<double>(i);
    }

    Parameters parameters;
    parameters.dt = -0.01;

    Measurement measurement;
    measurement.z = {0.1, 0.2, 0.3};

    Track sequential = initial;
    Track parallel = initial;

    if (original_sequential_step(sequential, measurement, parameters)) {
        return false;
    }

    if (original_parallel_step(parallel, measurement, parameters, 2)) {
        return false;
    }

    return unchanged(sequential, initial) &&
           unchanged(parallel, initial);
}

bool test_nonfinite_measurement_does_not_mutate()
{
    Track initial{};
    initial.x = {1, 2, 3, 4, 5, 6};

    for (std::size_t i = 0; i < STATE_DIM; ++i) {
        initial.P[i * STATE_DIM + i] = 1.0;
    }

    Parameters parameters;

    Measurement measurement;
    measurement.z = {
        0.1,
        std::numeric_limits<double>::quiet_NaN(),
        0.3
    };

    Track sequential = initial;
    Track parallel = initial;

    if (original_sequential_step(sequential, measurement, parameters)) {
        return false;
    }

    if (original_parallel_step(parallel, measurement, parameters, 2)) {
        return false;
    }

    return unchanged(sequential, initial) &&
           unchanged(parallel, initial);
}

}

int main()
{
    std::cout << "===== ORIGINAL LKF EDGE-CASE VALIDATION =====\n";

    if (!test_singular_innovation_is_transactional()) {
        std::cerr << "[FAILED] Singular innovation handling / rollback\n";
        return EXIT_FAILURE;
    }

    std::cout << "[PASSED] Singular innovation handling / rollback\n";

    if (!test_invalid_parameters_do_not_mutate()) {
        std::cerr << "[FAILED] Invalid parameter handling / rollback\n";
        return EXIT_FAILURE;
    }

    std::cout << "[PASSED] Invalid parameter handling / rollback\n";

    if (!test_nonfinite_measurement_does_not_mutate()) {
        std::cerr << "[FAILED] Non-finite measurement handling / rollback\n";
        return EXIT_FAILURE;
    }

    std::cout << "[PASSED] Non-finite measurement handling / rollback\n";
    std::cout << "All original LKF edge-case tests passed.\n";

    return EXIT_SUCCESS;
}