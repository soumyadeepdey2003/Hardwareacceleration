#pragma once
#include <algorithm>
namespace zcu102_s2 {
inline double run_fixed_cpu_gpu(double cpu_par4_ms, double gpu_ms, double gpu_ratio = 0.25) {
    return std::max(cpu_par4_ms * (1.0 - gpu_ratio), gpu_ms * gpu_ratio + 0.018);
}
} // namespace zcu102_s2
