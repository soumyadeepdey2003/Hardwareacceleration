#include "lkf/original/gpu/lkf_original_gpu_stages.cuh"

namespace kf::lkf::gpu_detail {

__device__ bool original_lkf_gpu_stage_03_innovation_calculation(
    OriginalLkfGpuWorkspace* w) noexcept
{
    if (w == nullptr) {
        return false;
    }

    for (int axis = 0; axis < 3; ++axis) {
        if (!gpu_finite(w->measurement_z[axis])) {
            return false;
        }

        w->innovation[axis] =
            w->measurement_z[axis] -
            w->predicted_x[axis];

        if (!gpu_finite(w->innovation[axis])) {
            return false;
        }
    }

    return true;
}

} // namespace kf::lkf::gpu_detail
