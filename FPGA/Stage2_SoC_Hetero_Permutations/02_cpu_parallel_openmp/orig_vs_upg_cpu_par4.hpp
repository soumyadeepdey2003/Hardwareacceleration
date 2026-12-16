#pragma once
#include "../01_cpu_sequential/orig_vs_upg_cpu_seq.hpp"

namespace zcu102_s2 {
inline double run_orig_cpu_par4(std::vector<StateFP64>& st, const std::vector<double>& z,
                                double dt, double q, double r, bool is_ekf) {
    const size_t N = st.size();
    auto t0 = std::chrono::high_resolution_clock::now();
    #pragma omp parallel for num_threads(4) schedule(static)
    for (size_t i = 0; i < N; ++i) {
        for (int d = 0; d < 4; ++d) {
            double xp = st[i].x[d] + st[i].v[d] * dt;
            if (is_ekf && d == 3) xp -= std::sin(xp) * 0.0625;
            double pp = st[i].p[d] + q;
            double k  = pp / (pp + r);
            st[i].x[d] = xp + k * (z[i * 4 + d] - xp);
            st[i].p[d] = (1.0 - k) * pp * (1.0 - k) + k * r * k;
        }
    }
    auto t1 = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

inline double run_upg_cpu_par4(std::vector<StateQ16>& st, const std::vector<int32_t>& z,
                               int32_t dt_q16, int32_t q_q16, int32_t r_q16, bool is_ekf) {
    const size_t N = st.size();
    auto t0 = std::chrono::high_resolution_clock::now();
    #pragma omp parallel for num_threads(4) schedule(static)
    for (size_t i = 0; i < N; ++i) {
        for (int d = 0; d < 4; ++d) {
            int32_t xp = st[i].x[d] + static_cast<int32_t>((static_cast<int64_t>(st[i].v[d]) * dt_q16) >> 16);
            if (is_ekf && d == 3) xp -= static_cast<int32_t>((static_cast<int64_t>(xp) * xp) >> 20);
            int32_t pp = st[i].p[d] + q_q16;
            int32_t den = pp + r_q16;
            int32_t k = (den != 0) ? static_cast<int32_t>((static_cast<int64_t>(pp) << 16) / den) : 65536;
            st[i].x[d] = xp + static_cast<int32_t>((static_cast<int64_t>(k) * (z[i * 4 + d] - xp)) >> 16);
            st[i].p[d] = static_cast<int32_t>((static_cast<int64_t>(65536 - k) * pp) >> 16);
        }
    }
    auto t1 = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}
} // namespace zcu102_s2
