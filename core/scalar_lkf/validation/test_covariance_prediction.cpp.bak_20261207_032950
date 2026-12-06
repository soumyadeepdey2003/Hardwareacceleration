#include "test_support.hpp"
bool test_covariance_prediction() {
    auto t=validation::fixture();
    auto p=validation::parameters();
    reference_lkf::Track a{},b{};
    if(!reference_lkf::predict(t,p,a)) return false;
    if(!scalar_lkf::predict(t,p,b)) return false;
    for(int i=0;i<36;++i)
        if(!validation::close(a.P[i],b.P[i])) return false;
    return true;
}