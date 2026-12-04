#include "lkf/upgraded/steps/step_04_innovation_covariance.hpp"

namespace kf::lkf::upgraded {

void calculate_innovation_covariance(
    const LkfCovariance& predicted,
    const LkfMeasurement& measurement,
    LkfInnovationCovariance& innovation_covariance)
{
    LkfInnovationCovariance result{};

    // Six independent elements of symmetric S = A(-) + R.

    result.S[0] = predicted.A[0] + measurement.R[0];
    result.S[4] = predicted.A[4] + measurement.R[4];
    result.S[8] = predicted.A[8] + measurement.R[8];

    result.S[1] = predicted.A[1] + measurement.R[1];
    result.S[2] = predicted.A[2] + measurement.R[2];
    result.S[5] = predicted.A[5] + measurement.R[5];

    result.S[3] = result.S[1];
    result.S[6] = result.S[2];
    result.S[7] = result.S[5];

    innovation_covariance = result;
}

}
