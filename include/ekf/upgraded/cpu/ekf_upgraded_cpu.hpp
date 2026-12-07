#pragma once

#include "ekf/upgraded/ekf_upgraded.hpp"

namespace kf::ekf::upgraded::cpu {

bool sequential_step(
    EkfTrack& track,
    const EkfMeasurement& measurement,
    double dt,
    double acceleration_noise_std
);

bool parallel_step(
    const EkfTrack* input_tracks,
    const EkfMeasurement* measurements,
    std::size_t count,
    double dt,
    double acceleration_noise_std,
    EkfTrack* output_tracks
);

}
