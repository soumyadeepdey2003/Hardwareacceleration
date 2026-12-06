#include "test_support.hpp"
bool test_failure_preserves_output() {
    auto t=validation::fixture();
    auto p=validation::parameters();
    p.dt=-1.0;
    reference_lkf::Track output=validation::fixture();
    const auto original=output;
    if(scalar_lkf::predict(t,p,output)) return false;
    return validation::same(output,original,0.0);
}