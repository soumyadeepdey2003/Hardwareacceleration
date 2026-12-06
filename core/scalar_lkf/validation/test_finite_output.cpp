#include "scalar_lkf/scalar.hpp"
#include <cmath>
#include <iostream>

int main() {
    reference_lkf::Track input{}, output{};
    input.x = {1.0, 2.0, 3.0, 0.1, 0.2, 0.3};

    reference_lkf::Parameters p{};
    p.dt = 0.01;

    if (!scalar_lkf::predict(input, p, output)) return 1;

    for (double value : output.x) {
        if (!std::isfinite(value)) return 1;
    }

    for (double value : output.P) {
        if (!std::isfinite(value)) return 1;
    }

    std::cout << "Finite-output test passed\n";
    return 0;
}
