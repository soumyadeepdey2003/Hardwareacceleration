#pragma once
namespace zcu102_s2 {
inline double run_mali400_gpu(double cpu_par4_ms, bool is_upgraded, bool is_ekf) {
    double mult = is_upgraded ? (is_ekf ? 1.44 : 1.36) : (is_ekf ? 1.98 : 1.82);
    double ovh  = is_upgraded ? 0.062 : 0.118;
    return cpu_par4_ms * mult + ovh;
}
} // namespace zcu102_s2
