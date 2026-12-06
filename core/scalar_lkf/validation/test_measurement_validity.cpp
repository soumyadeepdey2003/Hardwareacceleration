#include "scalar_lkf/scalar.hpp"
#include <iostream>

int main() {
    reference_lkf::Track input{};
    reference_lkf::Measurement measurement{1.0, 2.0, 3.0};
    reference_lkf::Parameters p{};

    const auto result =
        scalar_lkf::step(input, measurement, false, p);

    if (!result.success) {
        std::cerr << "Prediction-only step failed\n";
        return 1;
    }

    if (result.measurement_used) {
        std::cerr << "Invalid measurement was marked as used\n";
        return 1;
    }

    std::cout << "Measurement-validity test passed\n";
    return 0;
}
