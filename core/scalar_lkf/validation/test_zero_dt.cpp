#include "scalar_lkf/scalar.hpp"
#include <iostream>

int main() {
    reference_lkf::Track input{}, output{};
    reference_lkf::Parameters p{};
    p.dt = 0.0;

    if (!scalar_lkf::predict(input, p, output)) {
        std::cerr << "Zero dt was rejected\n";
        return 1;
    }

    std::cout << "Zero-dt test passed\n";
    return 0;
}
