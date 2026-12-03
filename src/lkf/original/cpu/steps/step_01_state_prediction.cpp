#include "lkf/original/steps/step_01_state_prediction.hpp"

namespace kf::lkf::original {

void predict_state(
    const LkfState& previous,
    double dt,
    LkfState& predicted)
{
    predicted = previous;

    for (int axis = 0; axis < 3; ++axis) {
        predicted.value[axis] =
            previous.value[axis] + dt * previous.value[axis + 3];
    }
}

} // namespace kf::lkf::original
