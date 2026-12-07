#pragma once

#include "lkf/lkf_types.hpp"
#include <vector>

namespace kf::lkf::original {

struct Track {
    State state{};
    Covariance covariance{};
};

using Parameters = FilterParameters;

bool original_cuda_available() noexcept;

bool original_batch_cuda(
    const std::vector<Track>& input,
    const std::vector<Measurement>& measurements,
    const Parameters& parameters,
    std::vector<Track>& output,
    double* kernel_ms = nullptr
);

} // namespace kf::lkf::original
