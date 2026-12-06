#include "test_support.hpp"
bool test_prediction_only() {
    auto t=validation::fixture();
    auto p=validation::parameters();
    auto z=validation::measurement();
    auto a=reference_lkf::step(t,z,false,p);
    auto b=scalar_lkf::step(t,z,false,p);
    return a.success && b.success &&
           !a.measurement_used && !b.measurement_used &&
           validation::compare(a.track,b.track);
}