#include "test_support.hpp"
bool test_invalid_dt() {
    auto t=validation::fixture();
    auto p=validation::parameters();
    p.dt=0.0;
    reference_lkf::Track output{};
    return !scalar_lkf::predict(t,p,output);
}