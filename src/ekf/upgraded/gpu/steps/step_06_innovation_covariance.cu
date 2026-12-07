#include "ekf/upgraded/gpu/ekf_upgraded_gpu_stages.cuh"
namespace kf::ekf::upgraded::gpu_detail {
__device__ bool upgraded_ekf_gpu_stage_06_innovation_covariance(UpgradedEkfGpuWorkspace* w) noexcept {
    if (!w || w->measurement_valid == 0) return false;
    double HA[9]{};
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            HA[3 * r + c] = w->H[6 * r + 0] * w->predicted_A[0 * 3 + c]
                          + w->H[6 * r + 1] * w->predicted_A[1 * 3 + c]
                          + w->H[6 * r + 2] * w->predicted_A[2 * 3 + c];
    for (int r = 0; r < 3; ++r) {
        for (int c = r; c < 3; ++c) {
            const double hph = HA[3 * r + 0] * w->H[6 * c + 0]
                             + HA[3 * r + 1] * w->H[6 * c + 1]
                             + HA[3 * r + 2] * w->H[6 * c + 2];
            const double val = hph + 0.5 * (w->measurement_R[3 * r + c] + w->measurement_R[3 * c + r]);
            if (!gpu_finite(val)) return false;
            w->S[3 * r + c] = w->S[3 * c + r] = val;
        }
    }
    return true;
}
}
