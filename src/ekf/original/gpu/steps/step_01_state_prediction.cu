#include "ekf/original/gpu/ekf_original_gpu_stages.cuh"

namespace kf::ekf::original::gpu_detail {

__device__ bool original_ekf_gpu_stage_01_state_prediction(
    OriginalEkfGpuWorkspace* w) noexcept
{
    if (!w || !gpu_finite(w->dt) || w->dt < 0.0)
        return false;

    for (int i = 0; i < 6; ++i) {
        if (!gpu_finite(w->input_x[i]))
            return false;
    }

    double res[6];
    res[0] = w->input_x[0] + w->dt * w->input_x[3];
    res[1] = w->input_x[1] + w->dt * w->input_x[4];
    res[2] = w->input_x[2] + w->dt * w->input_x[5];
    res[3] = w->input_x[3];
    res[4] = w->input_x[4];
    res[5] = w->input_x[5];

    for (int i = 0; i < 6; ++i) {
        if (!gpu_finite(res[i]))
            return false;
        w->predicted_x[i] = res[i];
    }

    return true;
}

} // namespace kf::ekf::original::gpu_detail
