#include "ekf/upgraded/gpu/ekf_upgraded_gpu_stages.cuh"
namespace kf::ekf::upgraded::gpu_detail {
__device__ bool upgraded_ekf_gpu_stage_04_measurement_jacobian(UpgradedEkfGpuWorkspace* w) noexcept {
    if (!w || !(w->rxy > 0.0) || !(w->range > 0.0)) return false;
    const double x = w->predicted_x[0], y = w->predicted_x[1], z = w->predicted_x[2];
    const double eta_xy = 1.0 / w->rxy, eta_r = 1.0 / w->range;
    const double eta_xy2 = eta_xy * eta_xy, eta_r2 = eta_r * eta_r, eta_r2xy = eta_r2 * eta_xy;
    for (int i = 0; i < 18; ++i) w->H[i] = 0.0;
    w->H[0] = x * eta_r; w->H[1] = y * eta_r; w->H[2] = z * eta_r;
    w->H[6] = -y * eta_xy2; w->H[7] = x * eta_xy2;
    w->H[12] = -x * z * eta_r2xy; w->H[13] = -y * z * eta_r2xy; w->H[14] = w->rxy * eta_r2;
    for (int i = 0; i < 18; ++i) if (!gpu_finite(w->H[i])) return false;
    return true;
}
}
