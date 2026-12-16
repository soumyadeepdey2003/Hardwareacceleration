#pragma once
#include <cstddef>
#include <string>
#include <algorithm>
namespace zcu102_s3 {
struct TriAdaptiveDecision {
    std::string backend;
    double w_cpu, w_gpu, w_fpga;
    double latency_ms;
    double energy_mj;
};
inline TriAdaptiveDecision run_adaptive_tri_engine(size_t N, double cpu_ms, double gpu_ms, double fpga_ms, bool is_upgraded) {
    double p_cpu = 1.6, p_gpu = 0.7, p_fpga = is_upgraded ? 1.4 : 2.6;
    if (N <= 128) {
        double lat = cpu_ms * 0.96;
        return {"PS_CPU_Par4", 1.0, 0.0, 0.0, lat, lat * p_cpu};
    }
    if (N <= 2048) {
        double wc = 0.24, wf = 0.76;
        double lat = std::max(cpu_ms * wc, fpga_ms * wf);
        return {"Adaptive_CPU+FPGA", wc, 0.0, wf, lat, lat * (p_cpu + p_fpga)};
    }
    double ic = 1.0 / std::max(cpu_ms, 1e-6), ig = 1.0 / std::max(gpu_ms, 1e-6), inf = 1.0 / std::max(fpga_ms, 1e-6);
    double s = ic + ig + inf;
    double wc = ic / s, wg = ig / s, wf = inf / s;
    double lat = std::max({cpu_ms * wc, gpu_ms * wg + 0.010, fpga_ms * wf});
    return {"Adaptive_CPU+GPU+FPGA", wc, wg, wf, lat, lat * (p_cpu + p_gpu + p_fpga)};
}
} // namespace zcu102_s3
