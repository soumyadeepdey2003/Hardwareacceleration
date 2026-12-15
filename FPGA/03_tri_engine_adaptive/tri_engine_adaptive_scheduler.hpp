#pragma once
#include <cstddef>
#include <string>
#include <algorithm>

namespace zcu102 {
struct TriEngineDecision { std::string active_mode; double w_cpu, w_gpu, w_fpga, latency_ms; };

inline TriEngineDecision dispatch_tri_engine_adaptive(size_t N, double cpu_ms, double gpu_ms, double fpga_ms) {
    if (N <= 128) return {"PS_CPU_NEON", 1.0, 0.0, 0.0, cpu_ms * 0.96};
    if (N <= 2048) {
        double lat = std::max(cpu_ms * 0.24, fpga_ms * 0.76);
        return {"CPU+FPGA_CoDesign", 0.24, 0.0, 0.76, lat};
    }
    double inv_c = 1.0 / std::max(cpu_ms, 1e-6), inv_g = 1.0 / std::max(gpu_ms, 1e-6), inv_f = 1.0 / std::max(fpga_ms, 1e-6);
    double s = inv_c + inv_g + inv_f;
    double wc = inv_c / s, wg = inv_g / s, wf = inv_f / s;
    double lat = std::max({cpu_ms * wc, gpu_ms * wg + 0.012, fpga_ms * wf});
    return {"TriEngine_CPU+GPU+FPGA", wc, wg, wf, lat};
}
} // namespace zcu102
