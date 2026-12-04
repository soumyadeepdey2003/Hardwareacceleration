#include "lkf/lkf_original_cpu.hpp"

#include <cmath>
#include <iostream>

using namespace kf::lkf;
using namespace kf::lkf::original::cpu;

namespace {

bool near(double a, double b) {
    return std::abs(a - b) <= 1e-12;
}

bool test_state_prediction() {
    State previous{};
    previous.value = {1, 2, 3, 4, 5, 6};

    State predicted{};

    if (!predict_state(previous, 0.5, predicted)) {
        return false;
    }

    return near(predicted.value[0], 3.0)
        && near(predicted.value[1], 4.5)
        && near(predicted.value[2], 6.0)
        && near(predicted.value[3], 4.0)
        && near(predicted.value[4], 5.0)
        && near(predicted.value[5], 6.0);
}

bool test_covariance_prediction() {
    Covariance previous{};

    for (std::size_t i = 0; i < 3; ++i) {
        previous.A[3 * i + i] = 1.0;
        previous.D[3 * i + i] = 2.0;
    }

    FilterParameters parameters{};
    parameters.dt = 0.5;
    parameters.acceleration_noise_std = 0.0;

    Covariance predicted{};

    if (!predict_covariance(previous, parameters, predicted)) {
        return false;
    }

    return near(predicted.A[0], 1.5)
        && near(predicted.A[4], 1.5)
        && near(predicted.A[8], 1.5)
        && near(predicted.C[0], 1.0)
        && near(predicted.D[0], 2.0);
}

bool test_process_noise() {
    Covariance previous{};

    FilterParameters parameters{};
    parameters.dt = 2.0;
    parameters.acceleration_noise_std = 3.0;

    Covariance predicted{};

    if (!predict_covariance(previous, parameters, predicted)) {
        return false;
    }

    return near(predicted.A[0], 36.0)
        && near(predicted.C[0], 36.0)
        && near(predicted.D[0], 36.0);
}

bool test_innovation() {
    State predicted{};
    predicted.value = {1, 2, 3, 0, 0, 0};

    Measurement measurement{};
    measurement.position = {4, 7, 9};

    Innovation result{};

    if (!calculate_innovation(predicted, measurement, result)) {
        return false;
    }

    return near(result.value[0], 3.0)
        && near(result.value[1], 5.0)
        && near(result.value[2], 6.0);
}

bool test_invalid_input() {
    State previous{};
    State output{};

    if (predict_state(previous, -1.0, output)) {
        return false;
    }

    FilterParameters parameters{};
    parameters.dt = 1.0;
    parameters.acceleration_noise_std = -1.0;

    Covariance covariance{};
    Covariance predicted{};

    if (predict_covariance(covariance, parameters, predicted)) {
        return false;
    }

    return true;
}

} // namespace

int main() {
    if (!test_state_prediction()) {
        std::cerr << "FAIL: state prediction\n";
        return 1;
    }

    if (!test_covariance_prediction()) {
        std::cerr << "FAIL: covariance prediction\n";
        return 1;
    }

    if (!test_process_noise()) {
        std::cerr << "FAIL: process noise\n";
        return 1;
    }

    if (!test_innovation()) {
        std::cerr << "FAIL: innovation\n";
        return 1;
    }

    if (!test_invalid_input()) {
        std::cerr << "FAIL: invalid input handling\n";
        return 1;
    }

    std::cout << "ALL ORIGINAL LKF CPU SMOKE TESTS PASSED\n";
    return 0;
}