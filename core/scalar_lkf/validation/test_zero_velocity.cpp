#include "scalar_lkf/scalar.hpp"
#include <cmath>
#include <iostream>

int main() {
    reference_lkf::Track input{};
    input.x = {2.0, -3.0, 4.0, 0.0, 0.0, 0.0};

    reference_lkf::Parameters p{};
    p.dt = 1.0;

    reference_lkf::Track output{};
    if (!scalar_lkf::predict(input, p, output)) return 1;

    for (int i = 0; i < 3; ++i) {
        if (std::abs(output.x[i] - input.x[i]) > 1e-12) return 1;
    }

    std::cout << "Zero-velocity test passed\n";
    return 0;
}
