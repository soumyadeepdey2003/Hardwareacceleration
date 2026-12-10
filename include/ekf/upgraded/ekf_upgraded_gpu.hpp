#pragma once

#include "ekf/ekf_types.hpp"
#include "ekf/upgraded/ekf_upgraded_types.hpp"
#include <cstddef>
#include <vector>

namespace kf::ekf::upgraded {

bool upgraded_cuda_available() noexcept;

bool upgraded_batch_cuda_ptr(
    const Track* input,
    const Measurement* measurements,
    std::size_t count,
    const Parameters& parameters,
    Track* output,
    double* kernel_ms = nullptr);

bool upgraded_batch_cuda(
    const std::vector<Track>& input,
    const std::vector<Measurement>& measurements,
    const Parameters& parameters,
    std::vector<Track>& output,
    double* kernel_ms = nullptr);

} // namespace kf::ekf::upgraded
