#include "common/lkf_types.hpp"

namespace kf::lkf::original {

void calculate_innovation(
    const LkfState& predicted,
    const LkfMeasurement& measurement,
    LkfInnovation& innovation
) {
    // y = Z - H*X(-)
    // Use the report's subtraction-to-negative-summation representation.
    const double negative_x = -predicted.value[0];
    const double negative_y = -predicted.value[1];
    const double negative_z = -predicted.value[2];

    innovation.value[0] = measurement.position[0] + negative_x;
    innovation.value[1] = measurement.position[1] + negative_y;
    innovation.value[2] = measurement.position[2] + negative_z;
}

} // namespace kf::lkf::original
