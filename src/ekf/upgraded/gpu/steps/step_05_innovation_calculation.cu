#include "ekf/upgraded/gpu/ekf_upgraded_gpu_stages.cuh"
namespace kf::ekf::upgraded::gpu_detail {
__device__ bool upgraded_ekf_gpu_stage_05_innovation_calculation(UpgradedEkfGpuWorkspace* w) noexcept {
    if (!w || w->measurement_valid == 0) return false;
    for (int i = 0; i < 3; ++i) {
        if (!gpu_finite(w->measurement_z[i]) || !gpu_finite(w->predicted_z[i])) return false;
        w->innovation[i] = w->measurement_z[i] - w->predicted_z[i];
    }
    constexpr double TWO_PI = 6.283185307179586476925286766559;
    w->innovation[1] = remainder(w->innovation[1], TWO_PI);
    for (int i = 0; i < 3; ++i) if (!gpu_finite(w->innovation[i])) return false;
    return true;
}
}
