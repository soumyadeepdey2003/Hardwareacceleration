#include "test_support.hpp"
bool test_invalid_measurement_variance() {
    auto t=validation::fixture();
    auto p=validation::parameters();
    p.measurement_variance=-1.0;
    auto z=validation::measurement();
    reference_lkf::Track output{};
    return !scalar_lkf::update(t,z,p,output);
}