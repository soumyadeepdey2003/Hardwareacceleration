#include "common/lkf_types.hpp"

namespace kf::lkf::original {

void predict_state(
    const LkfState& previous,
    double dt,
    LkfState& predicted
) {
    // Position prediction: one multiplication followed by one addition.
    const double x_displacement = dt * previous.value[3];
    const double y_displacement = dt * previous.value[4];
    const double z_displacement = dt * previous.value[5];

    predicted.value[0] = previous.value[0] + x_displacement;
    predicted.value[1] = previous.value[1] + y_displacement;
    predicted.value[2] = previous.value[2] + z_displacement;

    // Constant-velocity model: velocity components remain unchanged.
    predicted.value[3] = previous.value[3];
    predicted.value[4] = previous.value[4];
    predicted.value[5] = previous.value[5];
}

} // namespace kf::lkf::original
