#include "lkf/upgraded/steps/step_01_state_prediction.hpp"
namespace kf::lkf::upgraded {
void predict_state(const State& in, double dt, State& out) {
    out=in;
    out.value[0]=in.value[0]+dt*in.value[3];
    out.value[1]=in.value[1]+dt*in.value[4];
    out.value[2]=in.value[2]+dt*in.value[5];
}
}
