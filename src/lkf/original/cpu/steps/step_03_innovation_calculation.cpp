#include "lkf/original/steps/step_03_innovation_calculation.hpp"

namespace kf::lkf::original {

void calculate_innovation(
    const LkfState& predicted,
    const LkfMeasurement& measurement,
    LkfInnovation& innovation)
{
    for (int axis = 0; axis < 3; ++axis) {
        innovation.value[axis] =
            measurement.position[axis] - predicted.value[axis];
    }
}

} // namespace kf::lkf::original
