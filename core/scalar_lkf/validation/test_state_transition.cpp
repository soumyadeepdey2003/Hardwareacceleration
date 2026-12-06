#include "scalar_lkf/scalar.hpp"
#include <cmath>
#include <iostream>

int main() {
    reference_lkf::Track input{}, output{};
    input.x = {0.0, 0.0, 0.0, 2.0, -1.0, 0.5};

    reference_lkf::Parameters p{};
    p.dt = 0.5;

    if (!scalar_lkf::predict(input, p, output)) return 1;

    const double expected[3] = {1.0, -0.5, 0.25};

    for (int i = 0; i < 3; ++i) {
        if (std::abs(output.x[i] - expected[i]) > 1e-10) {
            std::cerr << "Incorrect constant-velocity transition\n";
            return 1;
        }
    }

    std::cout << "State-transition test passed\n";
    return 0;
}
