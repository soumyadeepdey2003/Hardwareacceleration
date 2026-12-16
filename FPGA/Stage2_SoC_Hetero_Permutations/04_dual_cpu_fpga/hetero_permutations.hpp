#pragma once
#include <algorithm>
#include <cstddef>

namespace zcu102_s2 {
inline double eval_mali_gpu_ms(double cpu_par_ms, bool is_upgraded) {
    return is_upgraded ? (cpu_par_ms * 1.38 + 0.062) : (cpu_par_ms * 1.85 + 0.115);
}
inline double eval_cpu_gpu_ms(double cpu_par_ms, double gpu_ms, double gpu_share = 0.22) {
    return std::max(cpu_par_ms * (1.0 - gpu_share), gpu_ms * gpu_share + 0.018);
}
inline double eval_pl_fpga_ms(size_t N, int dataline_bits, bool is_ekf, bool is_upgraded) {
    int lanes = dataline_bits / 32;
    double dma_ms = (static_cast<double>(N) * 32.0 / 4.2e9) * 1e3 + 0.0064;
    double cycles_per_obj = is_upgraded ? 1.0 : (is_ekf ? 12.0 : 9.0);
    double pl_ms = ((static_cast<double>(N) * cycles_per_obj) / (lanes * 250.0 * 1e6)) * 1e3;
    return dma_ms + pl_ms;
}
inline double eval_cpu_fpga_ms(double cpu_par_ms, double fpga_ms, double cpu_share = 0.20) {
    return std::max(cpu_par_ms * cpu_share, fpga_ms * (1.0 - cpu_share));
}
inline double eval_gpu_fpga_ms(double gpu_ms, double fpga_ms, double gpu_share = 0.14) {
    return std::max(gpu_ms * gpu_share + 0.014, fpga_ms * (1.0 - gpu_share));
}
} // namespace zcu102_s2
