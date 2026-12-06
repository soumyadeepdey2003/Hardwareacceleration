#include "scalar_lkf/scalar.hpp"
#include <cmath>
#include <iostream>

int main() {
    reference_lkf::Track input{}, first{}, second{};
    input.x = {1.0, 2.0, 3.0, 0.5, 0.25, -0.5};

    for (int i = 0; i < 6; ++i) input.P[i * 6 + i] = 1.0;

    reference_lkf::Parameters p{};
    p.dt = 0.2;

    if (!scalar_lkf::predict(input, p, first)) return 1;
    if (!scalar_lkf::predict(input, p, second)) return 1;

    for (int i = 0; i < 6; ++i) {
        if (first.x[i] != second.x[i]) return 1;
    }

    for (int i = 0; i < 36; ++i) {
        if (first.P[i] != second.P[i]) return 1;
    }

    std::cout << "Prediction-determinism test passed\n";
    return 0;
}
