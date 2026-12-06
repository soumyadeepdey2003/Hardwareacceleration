#include "test_support.hpp"
bool test_singular_innovation() {
    auto t=validation::fixture();
    auto p=validation::parameters();
    p.measurement_variance=1.0;
    for(int i=0;i<3;++i) t.P[i*6+i]=-1.0;
    auto z=validation::measurement();
    reference_lkf::Track output{};
    return !scalar_lkf::update(t,z,p,output);
}