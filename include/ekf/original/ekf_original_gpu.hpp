#pragma once

#include "ekf/ekf_types.hpp"
#include <cstddef>
#include <cuda_runtime_api.h>

namespace kf::ekf::original {

using kf::common::EkfTrack;
using kf::common::EkfMeasurement;

struct GpuBatchOptions {
    double dt = 0.0;
    double acceleration_noise_std = 0.0;
};

cudaError_t original_ekf_gpu_batch(
    const EkfTrack* input,
    const EkfMeasurement* measurements,
    EkfTrack* output,
    std::size_t count,
    const GpuBatchOptions& options,
    cudaStream_t stream = nullptr
);

} // namespace kf::ekf::original
