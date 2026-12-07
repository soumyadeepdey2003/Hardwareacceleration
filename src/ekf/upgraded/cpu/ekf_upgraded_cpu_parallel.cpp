#include "ekf/upgraded/cpu/ekf_upgraded_cpu.hpp"

namespace kf::ekf::upgraded::cpu {

bool parallel_step(
    const EkfTrack* input_tracks,
    const EkfMeasurement* measurements,
    std::size_t count,
    double dt,
    double acceleration_noise_std,
    EkfTrack* output_tracks)
{
    return upgraded_parallel_step(
        input_tracks,
        measurements,
        count,
        dt,
        acceleration_noise_std,
        output_tracks
    );
}

}
