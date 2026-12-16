#pragma once
#include <cstddef>
#include <algorithm>
namespace zcu102_s3 {
inline double run_adaptive_cpu_fpga(size_t N, double cpu_ms, double fpga_ms) {
    if (N <= 128) return cpu_ms;
    double ic = 1.0 / std::max(cpu_ms, 1e-6), inf = 1.0 / std::max(fpga_ms, 1e-6);
    double wc = ic / (ic + inf), wf = inf / (ic + inf);
    return std::max(cpu_ms * wc, fpga_ms * wf);
}
} // namespace zcu102_s3
