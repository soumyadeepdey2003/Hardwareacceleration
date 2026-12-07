#include "lkf/upgraded/gpu/lkf_upgraded_gpu_stages.cuh"

namespace kf::lkf::upgraded::gpu_detail {

__device__ bool upgraded_lkf_gpu_stage_01_state_prediction(
    UpgradedLkfGpuWorkspace* w) noexcept
{
    if (!w || !gpu_finite(w->dt) || w->dt < 0.0)
        return false;

    for (int i = 0; i < 6; ++i) {
        if (!gpu_finite(w->input_x[i]))
            return false;
    }

    w->predicted_x[0] = w->input_x[0] + w->dt * w->input_x[3];
    w->predicted_x[1] = w->input_x[1] + w->dt * w->input_x[4];
    w->predicted_x[2] = w->input_x[2] + w->dt * w->input_x[5];
    w->predicted_x[3] = w->input_x[3];
    w->predicted_x[4] = w->input_x[4];
    w->predicted_x[5] = w->input_x[5];

    for (int i = 0; i < 6; ++i) {
        if (!gpu_finite(w->predicted_x[i]))
            return false;
    }
    return true;
}

} // namespace kf::lkf::upgraded::gpu_detail
