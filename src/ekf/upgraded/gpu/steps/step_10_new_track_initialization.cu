#include "ekf/upgraded/gpu/ekf_upgraded_gpu_stages.cuh"
namespace kf::ekf::upgraded::gpu_detail {
__device__ bool upgraded_ekf_gpu_stage_10_new_track_initialization(
    const double measurement_z[3], int measurement_valid,
    const double initial_A[9], const double initial_C[9], const double initial_D[9],
    double out_x[6], double out_A[9], double out_C[9], double out_D[9]) noexcept
{
    if (measurement_valid == 0 || !measurement_z || !initial_A || !initial_C || !initial_D || !out_x || !out_A || !out_C || !out_D)
        return false;
    const double r = measurement_z[0], az = measurement_z[1], el = measurement_z[2];
    if (!gpu_finite(r) || !gpu_finite(az) || !gpu_finite(el) || r <= 0.0) return false;
    const double cos_el = cos(el);
    out_x[0] = r * cos_el * cos(az);
    out_x[1] = r * cos_el * sin(az);
    out_x[2] = r * sin(el);
    out_x[3] = out_x[4] = out_x[5] = 0.0;
    for (int i = 0; i < 6; ++i) if (!gpu_finite(out_x[i])) return false;
    for (int i = 0; i < 9; ++i) {
        if (!gpu_finite(initial_A[i]) || !gpu_finite(initial_C[i]) || !gpu_finite(initial_D[i])) return false;
        out_A[i] = initial_A[i]; out_C[i] = initial_C[i]; out_D[i] = initial_D[i];
    }
    return true;
}
}
