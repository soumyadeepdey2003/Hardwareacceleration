#pragma once

#include "ekf/ekf_types.hpp"

namespace kf::ekf::original {

using kf::common::EkfState;
using kf::common::EkfCovariance;
using kf::common::EkfMeasurement;
using kf::common::EkfTrack;
using kf::common::EkfWorkspace;
using kf::common::EkfInnovation;
using kf::common::EkfKalmanGain;
using kf::common::EkfJacobian;
using kf::common::EkfInnovationCovariance;
using kf::common::EkfPredictedMeasurement;

// Stage 1
bool predict_state(
    const EkfState& previous,
    double dt,
    EkfState& predicted
);

// Stage 2
bool predict_covariance(
    const EkfCovariance& previous,
    double dt,
    double acceleration_noise_std,
    EkfCovariance& predicted
);

// Stage 3
bool predict_measurement(
    const EkfState& predicted,
    EkfWorkspace& workspace
);

// Stage 4
bool calculate_measurement_jacobian(
    const EkfState& predicted,
    EkfWorkspace& workspace
);

// Stage 5
bool calculate_innovation(
    const EkfMeasurement& measurement,
    EkfWorkspace& workspace
);

// Stage 6
bool calculate_innovation_covariance(
    const EkfCovariance& predicted,
    const EkfMeasurement& measurement,
    EkfWorkspace& workspace
);

// Stage 7
bool calculate_kalman_gain(
    const EkfCovariance& predicted,
    EkfWorkspace& workspace
);

// Stage 8
bool correct_state(
    const EkfState& predicted,
    EkfWorkspace& workspace,
    EkfState& corrected
);

// Stage 9
bool correct_covariance(
    const EkfCovariance& predicted,
    const EkfMeasurement& measurement,
    EkfWorkspace& workspace,
    EkfCovariance& corrected
);

// Stage 10
bool initialize_track(
    const EkfMeasurement& measurement,
    const EkfCovariance& initial_covariance,
    EkfTrack& track
);

bool original_sequential_step(
    EkfTrack& track,
    const EkfMeasurement& measurement,
    double dt,
    double acceleration_noise_std
);


// Single-track CPU interface.
bool original_cpu_step(
    EkfTrack& track,
    const EkfMeasurement& measurement,
    double dt,
    double acceleration_noise_std
);

// Transactional multi-track parallel CPU interface.
bool original_parallel_step(
    const EkfTrack* input_tracks,
    const EkfMeasurement* measurements,
    std::size_t count,
    double dt,
    double acceleration_noise_std,
    EkfTrack* output_tracks
);

} // namespace kf::ekf::original

