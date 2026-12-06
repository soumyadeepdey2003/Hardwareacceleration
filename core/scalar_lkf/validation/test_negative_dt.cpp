#include "scalar_lkf/scalar.hpp"
#include <iostream>

int main() {
    reference_lkf::Track input{}, output{};
    reference_lkf::Parameters p{};
    p.dt = -0.1;

    if (scalar_lkf::predict(input, p, output)) {
        std::cerr << "Negative dt was unexpectedly accepted\n";
        return 1;
    }

    std::cout << "Negative-dt rejection test passed\n";
    return 0;
}
