#include "lkf/upgraded/steps/step_06_state_correction.hpp"
namespace kf::lkf::upgraded {
void correct_state(const State& x, const Innovation& y, const KalmanGain& k, State& o) {
    o=x;
    for(int r=0;r<6;++r) {
        double correction=0.0;
        for(int c=0;c<3;++c) correction+=k.value[3*r+c]*y.value[c];
        o.value[r]=x.value[r]+correction;
    }
}
}
