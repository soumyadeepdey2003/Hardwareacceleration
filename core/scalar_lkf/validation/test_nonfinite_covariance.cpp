#include "scalar_lkf/scalar.hpp"
#include <limits>
#include <iostream>

int main() {
    reference_lkf::Track input{}, output{};
    input.P[0] = std::numeric_limits<double>::infinity();

    reference_lkf::Parameters p{};

    if (scalar_lkf::predict(input, p, output)) {
        std::cerr << "Non-finite covariance was unexpectedly accepted\n";
        return 1;
    }

    std::cout << "Non-finite-covariance test passed\n";
    return 0;
}
