#include "ekf/original/gpu/ekf_original_gpu_stages.cuh"

namespace kf::ekf::original::gpu_detail {

__device__ bool original_ekf_gpu_stage_04_measurement_jacobian(
    OriginalEkfGpuWorkspace* w) noexcept
{
    if (!w)
        return false;

    const double x = w->predicted_x[0];
    const double y = w->predicted_x[1];
    const double z = w->predicted_x[2];
    const double rxy = w->rxy;
    const double range = w->range;

    if (!(rxy > 0.0) || !(range > 0.0) || !gpu_finite(rxy) || !gpu_finite(range))
        return false;

    const double eta_xy = 1.0 / rxy;
    const double eta_range = 1.0 / range;
    const double eta_xy2 = eta_xy * eta_xy;
    const double eta_range2 = eta_range * eta_range;
    const double eta_range2xy = eta_range2 * eta_xy;

    for (int i = 0; i < 18; ++i)
        w->H[i] = 0.0;

    w->H[0] = x * eta_range;
    w->H[1] = y * eta_range;
    w->H[2] = z * eta_range;

    w->H[6] = (-y) * eta_xy2;
    w->H[7] = x * eta_xy2;
    w->H[8] = 0.0;

    w->H[12] = (-x * z) * eta_range2xy;
    w->H[13] = (-y * z) * eta_range2xy;
    w->H[14] = rxy * eta_range2;

    for (int i = 0; i < 18; ++i) {
        if (!gpu_finite(w->H[i]))
            return false;
    }

    w->eta_xy = eta_xy;
    w->eta_range = eta_range;
    w->eta_xy2 = eta_xy2;
    w->eta_range2 = eta_range2;
    w->eta_range2xy = eta_range2xy;

    return true;
}

} // namespace kf::ekf::original::gpu_detail
