#include "ekf/original/gpu/ekf_original_gpu_stages.cuh"

namespace kf::ekf::original::gpu_detail {

__device__ bool original_ekf_gpu_stage_10_new_track_initialization(
    const double measurement_z[3],
    int measurement_valid,
    const double initial_A[9],
    const double initial_C[9],
    const double initial_D[9],
    double out_x[6],
    double out_A[9],
    double out_C[9],
    double out_D[9]) noexcept
{
    if (measurement_valid == 0 || !measurement_z ||
        !initial_A || !initial_C || !initial_D ||
        !out_x || !out_A || !out_C || !out_D)
        return false;

    const double range = measurement_z[0];
    const double azimuth = measurement_z[1];
    const double elevation = measurement_z[2];

    if (!gpu_finite(range) || !gpu_finite(azimuth) || !gpu_finite(elevation) || range <= 0.0)
        return false;

    const double cos_el = cos(elevation);
    double x[6];
    x[0] = range * cos_el * cos(azimuth);
    x[1] = range * cos_el * sin(azimuth);
    x[2] = range * sin(elevation);
    x[3] = 0.0;
    x[4] = 0.0;
    x[5] = 0.0;

    for (int i = 0; i < 6; ++i) {
        if (!gpu_finite(x[i]))
            return false;
        out_x[i] = x[i];
    }

    for (int i = 0; i < 9; ++i) {
        if (!gpu_finite(initial_A[i]) || !gpu_finite(initial_C[i]) || !gpu_finite(initial_D[i]))
            return false;
        out_A[i] = initial_A[i];
        out_C[i] = initial_C[i];
        out_D[i] = initial_D[i];
    }

    return true;
}

} // namespace kf::ekf::original::gpu_detail
