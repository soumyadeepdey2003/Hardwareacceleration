#include "scalar_lkf/scalar.hpp"
#include <limits>
#include <iostream>

int main() {
    reference_lkf::Track input{}, output{};
    input.x[0] = std::numeric_limits<double>::quiet_NaN();

    reference_lkf::Parameters p{};

    if (scalar_lkf::predict(input, p, output)) {
        std::cerr << "Non-finite state was unexpectedly accepted\n";
        return 1;
    }

    std::cout << "Non-finite-state test passed\n";
    return 0;
}
