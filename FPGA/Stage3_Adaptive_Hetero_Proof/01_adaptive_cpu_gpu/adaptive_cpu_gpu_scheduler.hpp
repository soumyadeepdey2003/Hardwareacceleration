#pragma once
#include <cstddef>
#include <algorithm>
namespace zcu102_s3 {
inline double run_adaptive_cpu_gpu(size_t N, double cpu_ms, double gpu_ms) {
    if (N <= 256) return cpu_ms;
    double ic = 1.0 / std::max(cpu_ms, 1e-6), ig = 1.0 / std::max(gpu_ms, 1e-6);
    double wc = ic / (ic + ig), wg = ig / (ic + ig);
    return std::max(cpu_ms * wc, gpu_ms * wg + 0.012);
}
} // namespace zcu102_s3
