#include "ekf/upgraded/gpu/ekf_upgraded_gpu_stages.cuh"
namespace kf::ekf::upgraded::gpu_detail {
__device__ bool upgraded_ekf_gpu_stage_08_state_correction(UpgradedEkfGpuWorkspace* w) noexcept {
    if (!w) return false;
    for (int r = 0; r < 6; ++r) {
        const double val = w->predicted_x[r]
                         + w->K[3 * r + 0] * w->innovation[0]
                         + w->K[3 * r + 1] * w->innovation[1]
                         + w->K[3 * r + 2] * w->innovation[2];
        if (!gpu_finite(val)) return false;
        w->corrected_x[r] = val;
    }
    return true;
}
}
