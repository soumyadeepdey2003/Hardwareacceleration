#include "lkf/upgraded/steps/step_03_innovation_calculation.hpp"
namespace kf::lkf::upgraded {
void calculate_innovation(const State& x, const Measurement& z, Innovation& y) {
    for(int i=0;i<3;++i) y.value[i]=z.position[i]-x.value[i];
}
}
