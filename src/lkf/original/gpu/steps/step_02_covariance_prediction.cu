#include "lkf/original/gpu/lkf_original_gpu_stages.cuh"

namespace kf::lkf::gpu_detail {

__device__ bool original_lkf_gpu_stage_02_covariance_prediction(
    OriginalLkfGpuWorkspace* w) noexcept
{
    if (w == nullptr ||
        !gpu_finite(w->dt) ||
        !gpu_finite(w->acceleration_variance) ||
        w->dt < 0.0 ||
        w->acceleration_variance < 0.0) {
        return false;
    }

    for (int i = 0; i < 36; ++i) {
        if (!gpu_finite(w->input_P[i])) {
            return false;
        }
    }

    double F[36]{};
    double FP[36]{};

    // Constant-velocity transition matrix.
    for (int i = 0; i < 6; ++i) {
        F[i * 6 + i] = 1.0;
    }

    for (int axis = 0; axis < 3; ++axis) {
        F[axis * 6 + axis + 3] = w->dt;
    }

    // FP = F * P.
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 6; ++j) {
            double sum = 0.0;

            for (int k = 0; k < 6; ++k) {
                sum += F[i * 6 + k] *
                       w->input_P[k * 6 + j];
            }

            FP[i * 6 + j] = sum;
        }
    }

    // P_pred = FP * F^T.
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 6; ++j) {
            double sum = 0.0;

            for (int k = 0; k < 6; ++k) {
                sum += FP[i * 6 + k] *
                       F[j * 6 + k];
            }

            w->predicted_P[i * 6 + j] = sum;
        }
    }

    const double dt2 = w->dt * w->dt;
    const double dt3 = dt2 * w->dt;
    const double dt4 = dt2 * dt2;

    const double qpp =
        w->acceleration_variance * dt4 / 4.0;

    const double qpv =
        w->acceleration_variance * dt3 / 2.0;

    const double qvv =
        w->acceleration_variance * dt2;

    // Isotropic white-acceleration process noise.
    for (int axis = 0; axis < 3; ++axis) {
        w->predicted_P[axis * 6 + axis] += qpp;

        w->predicted_P[axis * 6 + axis + 3] += qpv;

        w->predicted_P[(axis + 3) * 6 + axis] += qpv;

        w->predicted_P[(axis + 3) * 6 + axis + 3] += qvv;
    }

    for (int i = 0; i < 36; ++i) {
        if (!gpu_finite(w->predicted_P[i])) {
            return false;
        }
    }

    return true;
}

} // namespace kf::lkf::gpu_detail
