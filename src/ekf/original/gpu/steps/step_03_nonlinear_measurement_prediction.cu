#include "ekf/original/gpu/ekf_original_gpu_stages.cuh"

namespace kf::ekf::original::gpu_detail {

__device__ bool original_ekf_gpu_stage_03_measurement_prediction(
    OriginalEkfGpuWorkspace* w) noexcept
{
    if (!w)
        return false;

    const double x = w->predicted_x[0];
    const double y = w->predicted_x[1];
    const double z = w->predicted_x[2];

    if (!gpu_finite(x) || !gpu_finite(y) || !gpu_finite(z))
        return false;

    const double qxy = x * x + y * y;
    if (!(qxy > 0.0) || !gpu_finite(qxy))
        return false;

    const double rxy = sqrt(qxy);
    const double range = sqrt(qxy + z * z);

    if (!(rxy > 0.0) || !(range > 0.0) || !gpu_finite(range))
        return false;

    const double azimuth = atan2(y, x);
    const double elevation = atan2(z, rxy);

    if (!gpu_finite(azimuth) || !gpu_finite(elevation))
        return false;

    w->qxy = qxy;
    w->rxy = rxy;
    w->range = range;
    w->predicted_z[0] = range;
    w->predicted_z[1] = azimuth;
    w->predicted_z[2] = elevation;

    return true;
}

} // namespace kf::ekf::original::gpu_detail
