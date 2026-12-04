#include "lkf/upgraded/steps/step_01_state_prediction.hpp"

namespace kf::lkf::upgraded {

void predict_state(
    const LkfState& previous,
    double dt,
    LkfState& predicted)
{
    LkfState result{};

    result.value[0] = previous.value[0] + dt * previous.value[3];
    result.value[1] = previous.value[1] + dt * previous.value[4];
    result.value[2] = previous.value[2] + dt * previous.value[5];

    result.value[3] = previous.value[3];
    result.value[4] = previous.value[4];
    result.value[5] = previous.value[5];

    predicted = result;
}

}
