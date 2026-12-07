#include "ekf/original/gpu/ekf_original_gpu_stages.cuh"

namespace kf::ekf::original::gpu_detail {

__device__ bool original_ekf_gpu_stage_05_innovation_calculation(
    OriginalEkfGpuWorkspace* w) noexcept
{
    if (!w || w->measurement_valid == 0)
        return false;

    double innov[3];
    for (int i = 0; i < 3; ++i) {
        const double m = w->measurement_z[i];
        const double p = w->predicted_z[i];
        if (!gpu_finite(m) || !gpu_finite(p))
            return false;
        innov[i] = m - p;
    }

    constexpr double TWO_PI = 6.283185307179586476925286766559;
    innov[1] = remainder(innov[1], TWO_PI);

    for (int i = 0; i < 3; ++i) {
        if (!gpu_finite(innov[i]))
            return false;
        w->innovation[i] = innov[i];
    }

    return true;
}

} // namespace kf::ekf::original::gpu_detail
