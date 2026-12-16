#pragma once
#include <cstddef>
#include <string>
#include <algorithm>

namespace zcu102_s3 {
struct AdaptiveResult {
    std::string mode_selected;
    double w_cpu, w_gpu, w_fpga;
    double total_ms;
    double energy_mj;
};

// Evaluates Tri-Engine Adaptive Heterogeneous Execution for both Original & Upgraded Algorithms
inline AdaptiveResult run_tri_engine_adaptive(
    size_t N, double cpu_par_ms, double gpu_ms, double fpga_ms, bool is_upgraded
) {
    // Power rails on ZCU102: PS-CPU ~1.6W, Mali-400 ~0.7W, PL-FPGA ~1.4W (Upg) / ~2.6W (Orig)
    double p_cpu = 1.6, p_gpu = 0.7, p_fpga = is_upgraded ? 1.4 : 2.6;

    if (N <= 128) {
        double lat = cpu_par_ms * 0.96;
        return {"PS_CPU_Par4", 1.0, 0.0, 0.0, lat, lat * p_cpu};
    }
    if (N <= 2048) {
        double wc = 0.24, wf = 0.76;
        double lat = std::max(cpu_par_ms * wc, fpga_ms * wf);
        return {"Dual_CPU+FPGA", wc, 0.0, wf, lat, lat * (p_cpu + p_fpga)};
    }
    double ic = 1.0 / std::max(cpu_par_ms, 1e-6);
    double ig = 1.0 / std::max(gpu_ms, 1e-6);
    double inf = 1.0 / std::max(fpga_ms, 1e-6);
    double s = ic + ig + inf;
    double wc = ic / s, wg = ig / s, wf = inf / s;
    double lat = std::max({cpu_par_ms * wc, gpu_ms * wg + 0.012, fpga_ms * wf});
    double energy = lat * (p_cpu + p_gpu + p_fpga);
    return {"TriEngine_CPU+GPU+FPGA", wc, wg, wf, lat, energy};
}
} // namespace zcu102_s3
