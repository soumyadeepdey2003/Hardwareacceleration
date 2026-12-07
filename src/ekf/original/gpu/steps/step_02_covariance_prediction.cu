#include "ekf/original/gpu/ekf_original_gpu_stages.cuh"

namespace kf::ekf::original::gpu_detail {

__device__ bool original_ekf_gpu_stage_02_covariance_prediction(
    OriginalEkfGpuWorkspace* w) noexcept
{
    if (!w || !gpu_finite(w->dt) || !gpu_finite(w->acceleration_noise_std) ||
        w->dt < 0.0 || w->acceleration_noise_std < 0.0)
        return false;

    const double dt = w->dt;
    const double dt2 = dt * dt;
    const double dt3 = dt2 * dt;
    const double dt4 = dt3 * dt;

    const double sigma2 = w->acceleration_noise_std * w->acceleration_noise_std;
    const double qpp = sigma2 * dt4 * 0.25;
    const double qpv = sigma2 * dt3 * 0.5;
    const double qvv = sigma2 * dt2;

    double resA[9]{};
    double resC[9]{};
    double resD[9]{};

    for (int a = 0; a < 3; ++a) {
        for (int b = a; b < 3; ++b) {
            const int idx = a * 3 + b;
            const int tidx = b * 3 + a;

            double val = w->input_A[idx]
                       + dt * w->input_C[idx]
                       + dt * w->input_C[tidx]
                       + dt2 * w->input_D[idx];
            if (a == b)
                val += qpp;

            resA[idx] = val;
            resA[tidx] = val;
        }
    }

    for (int a = 0; a < 3; ++a) {
        for (int b = 0; b < 3; ++b) {
            const int idx = a * 3 + b;
            double val = w->input_C[idx] + dt * w->input_D[idx];
            if (a == b)
                val += qpv;
            resC[idx] = val;
        }
    }

    for (int a = 0; a < 3; ++a) {
        for (int b = a; b < 3; ++b) {
            const int idx = a * 3 + b;
            const int tidx = b * 3 + a;
            double val = w->input_D[idx];
            if (a == b)
                val += qvv;
            resD[idx] = val;
            resD[tidx] = val;
        }
    }

    for (int i = 0; i < 9; ++i) {
        if (!gpu_finite(resA[i]) || !gpu_finite(resC[i]) || !gpu_finite(resD[i]))
            return false;
        w->predicted_A[i] = resA[i];
        w->predicted_C[i] = resC[i];
        w->predicted_D[i] = resD[i];
    }

    return true;
}

} // namespace kf::ekf::original::gpu_detail
