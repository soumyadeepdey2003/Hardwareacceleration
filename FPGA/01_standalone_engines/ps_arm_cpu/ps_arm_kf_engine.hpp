#pragma once
#include <vector>
#include <cstdint>
#include <cmath>
#include <chrono>

namespace zcu102 {
struct TrackStateQ16 { int32_t x[4]; int32_t v[4]; int32_t p[4]; };
inline int32_t float_to_q16(float val) { return static_cast<int32_t>(std::lround(val * 65536.0f)); }
inline float q16_to_float(int32_t val) { return static_cast<float>(val) / 65536.0f; }

inline double run_ps_arm_batch(
    std::vector<TrackStateQ16>& states, const std::vector<int32_t>& measurements,
    int32_t dt_q16, int32_t q_q16, int32_t r_q16, bool is_ekf, int num_threads
) {
    const size_t N = states.size();
    auto t0 = std::chrono::high_resolution_clock::now();
    #pragma omp parallel for num_threads(num_threads) schedule(static) if(num_threads > 1)
    for (size_t i = 0; i < N; ++i) {
        for (int d = 0; d < 4; ++d) {
            int64_t v_dt = (static_cast<int64_t>(states[i].v[d]) * dt_q16) >> 16;
            int32_t x_pred = states[i].x[d] + static_cast<int32_t>(v_dt);
            if (is_ekf && d == 3) x_pred -= static_cast<int32_t>((static_cast<int64_t>(x_pred) * x_pred) >> 20);
            int32_t p_pred = states[i].p[d] + q_q16;
            int32_t s_denom = p_pred + r_q16;
            int32_t k_gain = (s_denom != 0) ? static_cast<int32_t>((static_cast<int64_t>(p_pred) << 16) / s_denom) : 65536;
            int32_t innov = measurements[i * 4 + d] - x_pred;
            states[i].x[d] = x_pred + static_cast<int32_t>((static_cast<int64_t>(k_gain) * innov) >> 16);
            states[i].p[d] = static_cast<int32_t>((static_cast<int64_t>(65536 - k_gain) * p_pred) >> 16);
        }
    }
    auto t1 = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}
} // namespace zcu102
