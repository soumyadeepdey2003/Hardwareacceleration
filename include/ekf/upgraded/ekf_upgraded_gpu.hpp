#pragma once

#include "ekf/upgraded/ekf_upgraded_types.hpp"
#include <vector>

namespace kf::ekf::upgraded {

bool upgraded_cuda_available() noexcept;

bool upgraded_batch_cuda(
    const std::vector<Track>& input,
    const std::vector<Measurement>& measurements,
    const Parameters& parameters,
    std::vector<Track>& output,
    double* kernel_ms = nullptr
);

} // namespace kf::ekf::upgraded
