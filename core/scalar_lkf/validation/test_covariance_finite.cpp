#include "scalar_lkf/scalar.hpp"
#include <cmath>
#include <iostream>

int main() {
    reference_lkf::Track input{}, output{};

    for (int i = 0; i < 6; ++i) {
        input.P[i * 6 + i] = 1.0 + i;
    }

    reference_lkf::Parameters p{};
    p.dt = 0.25;
    p.acceleration_variance = 0.1;

    if (!scalar_lkf::predict(input, p, output)) return 1;

    for (double value : output.P) {
        if (!std::isfinite(value)) {
            std::cerr << "Covariance contains a non-finite value\n";
            return 1;
        }
    }

    std::cout << "Covariance-finite test passed\n";
    return 0;
}
