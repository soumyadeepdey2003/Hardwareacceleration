#ifndef KF_LKF_ORIGINAL_GPU_HPP
#define KF_LKF_ORIGINAL_GPU_HPP

#include "lkf/lkf_types.hpp"
#include <vector>

namespace kf {
namespace lkf {

bool original_cuda_available() noexcept;

// Input and output are separate so a failed GPU operation never partially
// modifies the caller's input. kernel_ms excludes packing and transfers.
bool original_batch_cuda(
    const std::vector<Track>& input,
    const std::vector<Measurement>& measurements,
    const Parameters& parameters,
    std::vector<Track>& output,
    double* kernel_ms = nullptr);

} // namespace lkf
} // namespace kf

#endif
