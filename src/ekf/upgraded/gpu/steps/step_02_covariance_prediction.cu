#include "ekf/upgraded/gpu/ekf_upgraded_gpu_stages.cuh"
namespace kf::ekf::upgraded::gpu_detail {
__device__ bool upgraded_ekf_gpu_stage_02_covariance_prediction(UpgradedEkfGpuWorkspace* w) noexcept {
    if (!w || !gpu_finite(w->dt) || w->dt < 0.0 || !gpu_finite(w->acceleration_noise_std) || w->acceleration_noise_std < 0.0) return false;
    const double dt = w->dt, dt2 = dt * dt, dt3 = dt2 * dt, dt4 = dt2 * dt2;
    const double q = w->acceleration_noise_std * w->acceleration_noise_std;
    const double qpp = q * dt4 * 0.25, qpv = q * dt3 * 0.5, qvv = q * dt2;
    for (int r = 0; r < 3; ++r) {
        for (int c = r; c < 3; ++c) {
            const int idx = 3 * r + c, tidx = 3 * c + r;
            double va = w->input_A[idx] + dt * (w->input_C[idx] + w->input_C[tidx]) + dt2 * w->input_D[idx];
            double vd = w->input_D[idx];
            if (r == c) { va += qpp; vd += qvv; }
            w->predicted_A[idx] = w->predicted_A[tidx] = va;
            w->predicted_D[idx] = w->predicted_D[tidx] = vd;
        }
        for (int c = 0; c < 3; ++c) {
            const int idx = 3 * r + c;
            double vc = w->input_C[idx] + dt * w->input_D[idx];
            if (r == c) vc += qpv;
            w->predicted_C[idx] = vc;
        }
    }
    for (int i = 0; i < 9; ++i)
        if (!gpu_finite(w->predicted_A[i]) || !gpu_finite(w->predicted_C[i]) || !gpu_finite(w->predicted_D[i])) return false;
    return true;
}
}
