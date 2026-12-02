#pragma once

#include "lkf/lkf_original.hpp"

#include <cstddef>
#include <vector>

namespace kf {
namespace lkf {

// Sequential batch execution.
// Each track is paired with the measurement at the same index.
bool original_batch_sequential(
    std::vector<Track>& tracks,
    const std::vector<Measurement>& measurements,
    const Parameters& parameters
);

// Track-level OpenMP execution.
// worker_count == 0 requests the OpenMP runtime default.
// If OpenMP is unavailable, this function safely falls back
// to sequential execution.
bool original_batch_openmp(
    std::vector<Track>& tracks,
    const std::vector<Measurement>& measurements,
    const Parameters& parameters,
    std::size_t worker_count = 0
);

bool original_batch_openmp_available() noexcept;

} // namespace lkf
} // namespace kf