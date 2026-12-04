#include "lkf/lkf_original_cpu.hpp"
#include "lkf/lkf_original_cpu_parallel.hpp"

#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

using namespace kf::lkf;
using namespace kf::lkf::original::cpu;

namespace {

bool near(double a, double b) {
    return std::abs(a - b) <= 1e-12;
}

bool same_state(const State& a, const State& b) {
    for (std::size_t i = 0; i < 6; ++i) {
        if (!near(a.value[i], b.value[i])) return false;
    }
    return true;
}

bool same_covariance(const Covariance& a, const Covariance& b) {
    for (std::size_t i = 0; i < 9; ++i) {
        if (!near(a.A[i], b.A[i])) return false;
        if (!near(a.C[i], b.C[i])) return false;
        if (!near(a.D[i], b.D[i])) return false;
    }
    return true;
}

bool test_parallel_state_prediction() {
    std::vector<State> input(32);

    for (std::size_t i = 0; i < input.size(); ++i) {
        input[i].value = {
            double(i), 2.0, 3.0,
            1.0, double(i + 1), 3.0
        };
    }

    std::vector<State> parallel;

    if (!parallel::predict_state_batch(input, 0.5, parallel, 4)) {
        return false;
    }

    if (parallel.size() != input.size()) return false;

    for (std::size_t i = 0; i < input.size(); ++i) {
        State reference{};

        if (!predict_state(input[i], 0.5, reference)) return false;
        if (!same_state(parallel[i], reference)) return false;
    }

    return true;
}

bool test_parallel_covariance_prediction() {
    std::vector<Covariance> input(16);

    for (std::size_t n = 0; n < input.size(); ++n) {
        for (std::size_t i = 0; i < 3; ++i) {
            input[n].A[3 * i + i] = double(n + 1);
            input[n].D[3 * i + i] = 2.0;
        }
    }

    FilterParameters parameters{};
    parameters.dt = 0.25;
    parameters.acceleration_noise_std = 0.2;

    std::vector<Covariance> parallel_output;

    if (!parallel::predict_covariance_batch(
        input, parameters, parallel_output, 4
    )) return false;

    if (parallel_output.size() != input.size()) return false;

    for (std::size_t i = 0; i < input.size(); ++i) {
        Covariance reference{};

        if (!predict_covariance(input[i], parameters, reference)) {
            return false;
        }

        if (!same_covariance(parallel_output[i], reference)) {
            return false;
        }
    }

    return true;
}

bool test_parallel_innovation() {
    std::vector<State> states(12);
    std::vector<Measurement> measurements(12);

    for (std::size_t i = 0; i < states.size(); ++i) {
        states[i].value[0] = double(i);
        states[i].value[1] = 2.0 * double(i);
        states[i].value[2] = 3.0 * double(i);

        measurements[i].position = {
            double(i) + 1.0,
            2.0 * double(i) + 2.0,
            3.0 * double(i) + 3.0
        };
    }

    std::vector<Innovation> output;

    if (!parallel::calculate_innovation_batch(
        states, measurements, output, 3
    )) return false;

    if (output.size() != states.size()) return false;

    for (const auto& value : output) {
        if (!near(value.value[0], 1.0)) return false;
        if (!near(value.value[1], 2.0)) return false;
        if (!near(value.value[2], 3.0)) return false;
    }

    return true;
}

bool test_failure_atomicity() {
    std::vector<State> input(2);
    input[1].value[0] = std::numeric_limits<double>::infinity();

    std::vector<State> output(1);
    output[0].value[0] = 123.0;

    if (parallel::predict_state_batch(input, 0.5, output, 2)) {
        return false;
    }

    return output.size() == 1 && near(output[0].value[0], 123.0);
}

bool test_mismatched_innovation_inputs() {
    std::vector<State> states(2);
    std::vector<Measurement> measurements(1);
    std::vector<Innovation> output(1);

    output[0].value[0] = 77.0;

    if (parallel::calculate_innovation_batch(
        states, measurements, output, 2
    )) return false;

    return output.size() == 1 && near(output[0].value[0], 77.0);
}

bool test_empty_batch() {
    std::vector<State> input;
    std::vector<State> output(2);

    if (!parallel::predict_state_batch(input, 1.0, output, 4)) {
        return false;
    }

    return output.empty();
}

} // namespace

int main() {
    if (!test_parallel_state_prediction()) {
        std::cerr << "FAIL: parallel state prediction\n";
        return 1;
    }

    if (!test_parallel_covariance_prediction()) {
        std::cerr << "FAIL: parallel covariance prediction\n";
        return 1;
    }

    if (!test_parallel_innovation()) {
        std::cerr << "FAIL: parallel innovation\n";
        return 1;
    }

    if (!test_failure_atomicity()) {
        std::cerr << "FAIL: failure atomicity\n";
        return 1;
    }

    if (!test_mismatched_innovation_inputs()) {
        std::cerr << "FAIL: mismatched input handling\n";
        return 1;
    }

    if (!test_empty_batch()) {
        std::cerr << "FAIL: empty batch handling\n";
        return 1;
    }

    std::cout << "ALL ORIGINAL LKF CPU PARALLEL TESTS PASSED\n";
    return 0;
}