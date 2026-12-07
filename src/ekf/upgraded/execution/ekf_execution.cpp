#include "ekf/upgraded/execution/ekf_execution.hpp"

namespace kf::ekf::upgraded::execution {

bool execute(
    const EkfTrack* input_tracks,
    const EkfMeasurement* measurements,
    std::size_t count,
    double dt,
    double acceleration_noise_std,
    EkfTrack* output_tracks,
    const ExecutionConfig& config)
{
    if (count == 0)
        return true;

    if (!input_tracks || !measurements || !output_tracks)
        return false;

    if (config.mode == ExecutionMode::OpenMP &&
        count >= config.minimum_parallel_tracks)
    {
        return cpu::parallel_step(
            input_tracks,
            measurements,
            count,
            dt,
            acceleration_noise_std,
            output_tracks
        );
    }

    for (std::size_t i = 0; i < count; ++i) {
        EkfTrack current = input_tracks[i];

        if (!cpu::sequential_step(
                current,
                measurements[i],
                dt,
                acceleration_noise_std))
            return false;

        output_tracks[i] = current;
    }

    return true;
}

}
