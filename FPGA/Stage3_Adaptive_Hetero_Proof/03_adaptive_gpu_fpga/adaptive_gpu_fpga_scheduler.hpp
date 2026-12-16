#pragma once
#include <cstddef>
#include <algorithm>
namespace zcu102_s3 {
inline double run_adaptive_gpu_fpga(size_t N, double gpu_ms, double fpga_ms) {
    if (N <= 512) return std::min(gpu_ms, fpga_ms);
    double ig = 1.0 / std::max(gpu_ms, 1e-6), inf = 1.0 / std::max(fpga_ms, 1e-6);
    double wg = ig / (ig + inf), wf = inf / (ig + inf);
    return std::max(gpu_ms * wg + 0.011, fpga_ms * wf);
}
} // namespace zcu102_s3
