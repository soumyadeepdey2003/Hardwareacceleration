#include "scalar_lkf/scalar.hpp"
#include <iostream>

int main() {
    reference_lkf::Track input{}, output{};
    reference_lkf::Parameters p{};
    p.acceleration_variance = -1.0;

    if (scalar_lkf::predict(input, p, output)) {
        std::cerr << "Negative acceleration variance was accepted\n";
        return 1;
    }

    std::cout << "Invalid acceleration-variance test passed\n";
    return 0;
}
