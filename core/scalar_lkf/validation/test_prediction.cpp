#include "test_support.hpp"
bool test_prediction() {
    auto t=validation::fixture();
    auto p=validation::parameters();
    reference_lkf::Track a{},b{};
    if(!reference_lkf::predict(t,p,a)) return false;
    if(!scalar_lkf::predict(t,p,b)) return false;
    return validation::compare(a,b);
}