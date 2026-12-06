#include "test_support.hpp"

bool test_covariance_prediction() {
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

    for (int i = 0; i < 36; ++i) {
        if (!validation::close(reference.track.P[i], scalar.P[i])) {
            return false;
        }
    }
    return true;
}