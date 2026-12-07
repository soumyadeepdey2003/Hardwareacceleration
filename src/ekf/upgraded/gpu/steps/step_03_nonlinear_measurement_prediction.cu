#include "ekf/upgraded/gpu/ekf_upgraded_gpu_stages.cuh"
namespace kf::ekf::upgraded::gpu_detail {
__device__ bool upgraded_ekf_gpu_stage_03_measurement_prediction(UpgradedEkfGpuWorkspace* w) noexcept {
    if (!w) return false;
    const double x = w->predicted_x[0], y = w->predicted_x[1], z = w->predicted_x[2];
    if (!gpu_finite(x) || !gpu_finite(y) || !gpu_finite(z)) return false;
    const double qxy = x * x + y * y;
    if (!(qxy > 0.0) || !gpu_finite(qxy)) return false;
    const double rxy = sqrt(qxy), range = sqrt(qxy + z * z);
    if (!(rxy > 0.0) || !(range > 0.0) || !gpu_finite(range)) return false;
    const double az = atan2(y, x), el = atan2(z, rxy);
    if (!gpu_finite(az) || !gpu_finite(el)) return false;
    w->qxy = qxy; w->rxy = rxy; w->range = range;
    w->predicted_z[0] = range; w->predicted_z[1] = az; w->predicted_z[2] = el;
    return true;
}
}
