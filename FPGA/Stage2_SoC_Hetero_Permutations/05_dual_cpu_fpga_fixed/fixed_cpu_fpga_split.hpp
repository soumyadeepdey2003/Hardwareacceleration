#pragma once
#include <cstddef>
#include <algorithm>
namespace zcu102_s2 {
inline double eval_pl_fpga_ms(size_t N, int dataline_bits, bool is_ekf, bool is_upgraded) {
    int lanes = dataline_bits / 32;
    double dma_ms = (static_cast<double>(N) * 32.0 / 4.2e9) * 1e3 + 0.0064;
    double cycles = is_upgraded ? 1.0 : (is_ekf ? 13.0 : 9.0);
    double core_ms = ((static_cast<double>(N) * cycles) / (lanes * 250.0 * 1e6)) * 1e3;
    return dma_ms + core_ms;
}
inline double run_fixed_cpu_fpga(double cpu_par4_ms, double fpga_ms, double cpu_ratio = 0.20) {
    return std::max(cpu_par4_ms * cpu_ratio, fpga_ms * (1.0 - cpu_ratio));
}
} // namespace zcu102_s2
