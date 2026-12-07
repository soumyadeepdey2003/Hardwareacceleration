#include "ekf/upgraded/cpu/ekf_upgraded_cpu.hpp"

namespace kf::ekf::upgraded::cpu {

bool sequential_step(
    EkfTrack& track,
    const EkfMeasurement& measurement,
    double dt,
    double acceleration_noise_std)
{
    return upgraded_sequential_step(
        track,
        measurement,
        dt,
        acceleration_noise_std
    );
}

}
