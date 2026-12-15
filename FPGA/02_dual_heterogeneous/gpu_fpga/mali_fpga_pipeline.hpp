#pragma once
#include <algorithm>
namespace zcu102 {
inline double run_gpu_fpga_hetero(double gpu_ms, double fpga_ms, double gpu_share = 0.15) {
    return std::max(gpu_ms * gpu_share + 0.014, fpga_ms * (1.0 - gpu_share));
}
} // namespace zcu102
