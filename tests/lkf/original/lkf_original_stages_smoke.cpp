#include "common/lkf_types.hpp"

#include <cmath>
#include <iomanip>
#include <iostream>

using namespace kf::common;
using namespace kf::lkf::original;

namespace {

bool close_enough(double actual, double expected) {
    return std::abs(actual - expected) <= 1.0e-10;
}

bool check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        return false;
    }
    return true;
}

} // namespace

int main() {
    LkfState previous_state{};
    previous_state.value = {
        1.0, 2.0, 3.0,
        0.5, -0.25, 1.0
    };

    LkfMeasurement measurement{};
    measurement.position = {1.2, 1.8, 3.4};
    measurement.R = {
        0.5, 0.0, 0.0,
        0.0, 0.6, 0.0,
        0.0, 0.0, 0.7
    };

    LkfCovariance previous_covariance{};
    previous_covariance.A = {
        4.0, 0.1, 0.2,
        0.1, 5.0, 0.3,
        0.2, 0.3, 6.0
    };

    previous_covariance.C = {
        0.2, 0.01, 0.02,
        0.03, 0.3, 0.04,
        0.05, 0.06, 0.4
    };

    previous_covariance.D = {
        1.0, 0.1, 0.2,
        0.1, 1.5, 0.3,
        0.2, 0.3, 2.0
    };

    constexpr double dt = 0.2;
    constexpr double acceleration_noise_std = 0.5;

    LkfState predicted_state{};
    LkfCovariance predicted_covariance{};
    LkfInnovation innovation{};
    LkfInnovationCovariance S{};

    predict_state(previous_state, dt, predicted_state);

    predict_covariance(
        previous_covariance,
        dt,
        acceleration_noise_std,
        predicted_covariance
    );

    calculate_innovation(
        predicted_state,
        measurement,
        innovation
    );

    calculate_innovation_covariance(
        predicted_covariance,
        measurement,
        S
    );

    bool passed = true;

    passed &= check(close_enough(predicted_state.value[0], 1.1),
                    "predicted x");
    passed &= check(close_enough(predicted_state.value[1], 1.95),
                    "predicted y");
    passed &= check(close_enough(predicted_state.value[2], 3.2),
                    "predicted z");
    passed &= check(close_enough(predicted_state.value[3], 0.5),
                    "predicted vx");
    passed &= check(close_enough(predicted_state.value[4], -0.25),
                    "predicted vy");
    passed &= check(close_enough(predicted_state.value[5], 1.0),
                    "predicted vz");

    passed &= check(close_enough(innovation.value[0], 0.1),
                    "innovation x");
    passed &= check(close_enough(innovation.value[1], -0.15),
                    "innovation y");
    passed &= check(close_enough(innovation.value[2], 0.2),
                    "innovation z");

    // Expected diagonal values from the report's covariance equations.
    passed &= check(close_enough(S.S[0], 4.6201),
                    "innovation covariance S11");
    passed &= check(close_enough(S.S[4], 5.7801),
                    "innovation covariance S22");
    passed &= check(close_enough(S.S[8], 6.9401),
                    "innovation covariance S33");

    // Verify symmetry of A(-), D(-), and S for this symmetric-R test input.
    passed &= check(close_enough(
        predicted_covariance.A[1], predicted_covariance.A[3]),
        "A symmetry (1,2)");

    passed &= check(close_enough(
        predicted_covariance.D[2], predicted_covariance.D[6]),
        "D symmetry (1,3)");

    passed &= check(close_enough(S.S[1], S.S[3]),
                    "S symmetry (1,2)");

    passed &= check(close_enough(S.S[2], S.S[6]),
                    "S symmetry (1,3)");

    if (!passed) {
        return 1;
    }

    std::cout << std::fixed << std::setprecision(6);

    std::cout << "Predicted state: ";
    for (double value : predicted_state.value) {
        std::cout << value << ' ';
    }

    std::cout << "\nInnovation: ";
    for (double value : innovation.value) {
        std::cout << value << ' ';
    }

    std::cout << "\nInnovation covariance diagonal: "
              << S.S[0] << ' '
              << S.S[4] << ' '
              << S.S[8] << '\n';

    std::cout << "LKF original stages 1-4: ALL TESTS PASSED\n";
    return 0;
}
