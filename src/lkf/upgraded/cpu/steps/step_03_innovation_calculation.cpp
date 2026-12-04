#include "lkf/upgraded/steps/step_03_innovation_calculation.hpp"

namespace kf::lkf::upgraded {

void calculate_innovation(
    const LkfState& predicted,
    const LkfMeasurement& measurement,
    LkfInnovation& innovation)
{
    LkfInnovation result{};

    result.value[0] =
        measurement.position[0] + (-predicted.value[0]);

    result.value[1] =
        measurement.position[1] + (-predicted.value[1]);

    result.value[2] =
        measurement.position[2] + (-predicted.value[2]);

    innovation = result;
}

}
