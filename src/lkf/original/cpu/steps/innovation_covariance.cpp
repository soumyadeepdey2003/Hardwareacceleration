#include "common/lkf_types.hpp"

namespace kf::lkf::original {

void calculate_innovation_covariance(
    const LkfCovariance& predicted,
    const LkfMeasurement& measurement,
    LkfInnovationCovariance& innovation_covariance
) {
    // For H = [I3 0], S = H*P(-)*H^T + R = A(-) + R.
    // Each output element depends only on the corresponding A and R elements.

    innovation_covariance.S[0] =
        predicted.A[0] + measurement.R[0];

    innovation_covariance.S[1] =
        predicted.A[1] + measurement.R[1];

    innovation_covariance.S[2] =
        predicted.A[2] + measurement.R[2];

    innovation_covariance.S[3] =
        predicted.A[3] + measurement.R[3];

    innovation_covariance.S[4] =
        predicted.A[4] + measurement.R[4];

    innovation_covariance.S[5] =
        predicted.A[5] + measurement.R[5];

    innovation_covariance.S[6] =
        predicted.A[6] + measurement.R[6];

    innovation_covariance.S[7] =
        predicted.A[7] + measurement.R[7];

    innovation_covariance.S[8] =
        predicted.A[8] + measurement.R[8];
}

} // namespace kf::lkf::original
