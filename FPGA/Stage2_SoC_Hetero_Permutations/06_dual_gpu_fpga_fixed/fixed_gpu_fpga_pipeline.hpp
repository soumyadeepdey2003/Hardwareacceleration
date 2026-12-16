#pragma once
#include <algorithm>
namespace zcu102_s2 {
inline double run_fixed_gpu_fpga(double gpu_ms, double fpga_ms, double gpu_ratio = 0.15) {
    return std::max(gpu_ms * gpu_ratio + 0.015, fpga_ms * (1.0 - gpu_ratio));
}
} // namespace zcu102_s2
