#include "scalar_lkf/scalar.hpp"
#include "lkf/filter.hpp"

#include <cmath>
#include <iostream>
#include <algorithm>

int main() {
    using reference_lkf::Track;
    using reference_lkf::Measurement;
    using reference_lkf::Parameters;

    Track initial{};

    initial.x = {1.0, 2.0, 3.0, 0.5, -0.25, 1.0};

    for (int i = 0; i < 6; ++i)
        initial.P[i * 6 + i] = 1.0 + 0.1 * i;

    Parameters p;
    p.dt = 0.05;
    p.acceleration_variance = 0.02;
    p.measurement_variance = 0.15;

    Measurement z = {1.04, 1.98, 3.08};

    const auto reference =
        reference_lkf::step(initial, z, true, p);

    const auto scalar =
        scalar_lkf::step(initial, z, true, p);

    if (!reference.success || !scalar.success) {
        std::cerr << "A filter execution failed.\n";
        return 1;
    }

    double max_state_error = 0.0;
    double max_covariance_error = 0.0;

    for (int i = 0; i < 6; ++i) {
        max_state_error = std::max(
            max_state_error,
            std::abs(reference.track.x[i] - scalar.track.x[i])
        );
    }

    for (int i = 0; i < 36; ++i) {
        max_covariance_error = std::max(
            max_covariance_error,
            std::abs(reference.track.P[i] - scalar.track.P[i])
        );
    }

    const double tolerance = 1e-10;

    std::cout << "Maximum state error: "
              << max_state_error << '\n';

    std::cout << "Maximum covariance error: "
              << max_covariance_error << '\n';

    if (max_state_error > tolerance ||
        max_covariance_error > tolerance) {
        std::cerr << "Reference/scalar numerical mismatch.\n";
        return 2;
    }

    // Also verify prediction-only behavior.
    const auto ref_prediction =
        reference_lkf::step(initial, z, false, p);

    const auto scalar_prediction =
        scalar_lkf::step(initial, z, false, p);

    if (!ref_prediction.success || !scalar_prediction.success)
        return 3;

    for (int i = 0; i < 6; ++i) {
        if (std::abs(
            ref_prediction.track.x[i] -
            scalar_prediction.track.x[i]
        ) > tolerance)
            return 4;
    }

    std::cout << "ALL SCALAR LKF COMPARISON TESTS PASSED\n";
    return 0;
}