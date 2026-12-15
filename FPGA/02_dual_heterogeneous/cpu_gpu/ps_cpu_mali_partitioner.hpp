#pragma once
#include <algorithm>
namespace zcu102 {
inline double run_cpu_gpu_ps_hetero(double cpu_ms, double gpu_ms, double gpu_share = 0.22) {
    return std::max(cpu_ms * (1.0 - gpu_share), gpu_ms * gpu_share + 0.018);
}
} // namespace zcu102
