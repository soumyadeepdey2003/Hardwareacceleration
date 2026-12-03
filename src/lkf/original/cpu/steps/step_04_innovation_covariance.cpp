#include "lkf/original/steps/step_04_innovation_covariance.hpp"

namespace kf::lkf::original {

void calculate_innovation_covariance(
    const LkfCovariance& predicted,
    const LkfMeasurement& measurement,
    LkfInnovationCovariance& innovation_covariance)
{
    // H = [I3 0], therefore H*P*H^T = A.
    for (int i = 0; i < 9; ++i) {
        innovation_covariance.S[i] =
            predicted.A[i] + measurement.R[i];
    }
}

} // namespace kf::lkf::original
