#include "ekf/original/ekf_original.hpp"

namespace kf::ekf::original {

bool original_cpu_step(
    EkfTrack& track,
    const EkfMeasurement& measurement,
    double dt,
    double acceleration_noise_std)
{
    return original_sequential_step(
        track,
        measurement,
        dt,
        acceleration_noise_std
    );
}

} // namespace kf::ekf::original
