#include "common/lkf_types.hpp"

#include <cmath>
#include <iostream>

using namespace kf::common;
using namespace kf::lkf::original;

int main() {
    LkfState state{};
    state.value = {1,2,3,0.5,0.25,0.1};

    LkfCovariance P{};
    P.A = {4,0,0, 0,5,0, 0,0,6};
    P.C = {0,0,0, 0,0,0, 0,0,0};
    P.D = {1,0,0, 0,1,0, 0,0,1};

    LkfMeasurement measurement{};
    measurement.position = {1.2,1.8,3.4};
    measurement.R = {
        1,0,0,
        0,1,0,
        0,0,1
    };

    LkfInnovationCovariance S{};
    for (int i = 0; i < 9; ++i)
        S.S[i] = P.A[i] + measurement.R[i];

    LkfKalmanGain K{};
    if (!calculate_kalman_gain(P,S,K)) {
        std::cerr << "Cholesky factorisation failed\n";
        return 1;
    }

    LkfInnovation innovation{};
    for (int i = 0; i < 3; ++i)
        innovation.value[i] =
            measurement.position[i] - state.value[i];

    LkfState corrected_state{};
    correct_state(state,innovation,K,corrected_state);

    LkfCovariance corrected_covariance{};
    correct_covariance(P,measurement,K,corrected_covariance);

    bool passed = true;

    for (double value : corrected_state.value)
        passed &= std::isfinite(value);

    for (double value : corrected_covariance.A)
        passed &= std::isfinite(value);

    for (double value : corrected_covariance.C)
        passed &= std::isfinite(value);

    for (double value : corrected_covariance.D)
        passed &= std::isfinite(value);

    // Check expected diagonal gain values.
    passed &= std::abs(K.K[0] - 0.8) < 1e-10;
    passed &= std::abs(K.K[4] - (5.0/6.0)) < 1e-10;
    passed &= std::abs(K.K[8] - (6.0/7.0)) < 1e-10;

    // Check posterior covariance symmetry.
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) {
            passed &= std::abs(
                corrected_covariance.A[i*3+j] -
                corrected_covariance.A[j*3+i]
            ) < 1e-10;

            passed &= std::abs(
                corrected_covariance.D[i*3+j] -
                corrected_covariance.D[j*3+i]
            ) < 1e-10;
        }

    if (!passed) {
        std::cerr << "Original LKF correction test FAILED\n";
        return 1;
    }

    std::cout << "Kalman gain: "
              << K.K[0] << " "
              << K.K[4] << " "
              << K.K[8] << '\n';

    std::cout << "Corrected state: ";
    for (double value : corrected_state.value)
        std::cout << value << " ";

    std::cout << "\nOriginal LKF stages 5-7: ALL TESTS PASSED\n";
    return 0;
}
