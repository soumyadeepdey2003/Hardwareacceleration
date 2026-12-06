#include "test_support.hpp"

bool test_prediction() {
    const auto input = validation::fixture();
    const auto p = validation::parameters();
    const reference_lkf::Measurement unused{};

    const auto reference =
        reference_lkf::step(input, unused, false, p);

    reference_lkf::Track scalar{};
    if (!reference.success ||
        !scalar_lkf::predict(input, p, scalar)) {
        return false;
    }

    return validation::compare(reference.track, scalar);
}