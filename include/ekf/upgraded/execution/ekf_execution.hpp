#pragma once

#include "ekf/upgraded/cpu/ekf_upgraded_cpu.hpp"
#include "ekf/upgraded/execution/ekf_execution_config.hpp"

namespace kf::ekf::upgraded::execution {

bool execute(
    const EkfTrack* input_tracks,
    const EkfMeasurement* measurements,
    std::size_t count,
    double dt,
    double acceleration_noise_std,
    EkfTrack* output_tracks,
    const ExecutionConfig& config
);

}
