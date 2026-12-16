#pragma once
#include <vector>
#include <cstdint>
#include <cmath>
#include <chrono>

namespace zcu102_s2 {
struct StateQ16 { int32_t x[4], v[4], p[4]; };
struct StateFP64 { double x[4], v[4], p[4]; };

inline int32_t to_q16(float v) { return static_cast<int32_t>(std::lround(v * 65536.0f)); }

// Original Heavy FP64 Sequential (1-thread) & Parallel (4-thread ARM Cortex-A53)
inline double run_orig_ps_cpu(std::vector<StateFP64>& st, const std::vector<double>& z,
                              double dt, double q, double r, bool is_ekf, int threads) {
    const size_t N = st.size();
    auto t0 = std::chrono::high_resolution_clock::now();
    #pragma omp parallel for num_threads(threads) schedule(static) if(threads > 1)
    for (size_t i = 0; i < N; ++i) {
        for (int d = 0; d < 4; ++d) {
            double xp = st[i].x[d] + st[i].v[d] * dt;
            if (is_ekf && d == 3) xp -= std::sin(xp) * 0.0625;
            double pp = st[i].p[d] + q;
            double k  = pp / (pp + r);
            double inn = z[i * 4 + d] - xp;
            st[i].x[d] = xp + k * inn;
            st[i].p[d] = (1.0 - k) * pp * (1.0 - k) + k * r * k; // Full Joseph FP64 form
        }
    }
    auto t1 = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

// Upgraded Lightweight Q16.16 Sequential (1-thread) & Parallel (4-thread ARM Cortex-A53)
inline double run_upg_ps_cpu(std::vector<StateQ16>& st, const std::vector<int32_t>& z,
                             int32_t dt_q16, int32_t q_q16, int32_t r_q16, bool is_ekf, int threads) {
    const size_t N = st.size();
    auto t0 = std::chrono::high_resolution_clock::now();
    #pragma omp parallel for num_threads(threads) schedule(static) if(threads > 1)
    for (size_t i = 0; i < N; ++i) {
        for (int d = 0; d < 4; ++d) {
            int32_t xp = st[i].x[d] + static_cast<int32_t>((static_cast<int64_t>(st[i].v[d]) * dt_q16) >> 16);
            if (is_ekf && d == 3) xp -= static_cast<int32_t>((static_cast<int64_t>(xp) * xp) >> 20);
            int32_t pp = st[i].p[d] + q_q16;
            int32_t den = pp + r_q16;
            int32_t k = (den != 0) ? static_cast<int32_t>((static_cast<int64_t>(pp) << 16) / den) : 65536;
            int32_t inn = z[i * 4 + d] - xp;
            st[i].x[d] = xp + static_cast<int32_t>((static_cast<int64_t>(k) * inn) >> 16);
            st[i].p[d] = static_cast<int32_t>((static_cast<int64_t>(65536 - k) * pp) >> 16);
        }
    }
    auto t1 = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}
} // namespace zcu102_s2
