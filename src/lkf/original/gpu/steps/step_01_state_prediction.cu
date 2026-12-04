#include "lkf/original/gpu/lkf_original_gpu_stages.cuh"

namespace kf::lkf::gpu_detail {

__device__ bool original_lkf_gpu_stage_01_state_prediction(
    OriginalLkfGpuWorkspace* w) noexcept
{
    if (w == nullptr ||
        !gpu_finite(w->dt) ||
        w->dt < 0.0) {
        return false;
    }

    for (int i = 0; i < 6; ++i) {
        if (!gpu_finite(w->input_x[i])) {
            return false;
        }
    }

    for (int axis = 0; axis < 3; ++axis) {
        w->predicted_x[axis] =
            w->input_x[axis] +
            w->dt * w->input_x[axis + 3];

        w->predicted_x[axis + 3] =
            w->input_x[axis + 3];
    }

    for (int i = 0; i < 6; ++i) {
        if (!gpu_finite(w->predicted_x[i])) {
            return false;
        }
    }

    return true;
}

} // namespace kf::lkf::gpu_detail
