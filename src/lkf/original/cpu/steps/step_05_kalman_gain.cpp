#include "lkf/original/steps/step_05_kalman_gain.hpp"

#include <cmath>

namespace kf::lkf::original {
namespace {

bool inverse3x3(
    const std::array<double, 9>& a,
    std::array<double, 9>& inverse)
{
    const double a00 = a[0], a01 = a[1], a02 = a[2];
    const double a10 = a[3], a11 = a[4], a12 = a[5];
    const double a20 = a[6], a21 = a[7], a22 = a[8];

    const double c00 = a11 * a22 - a12 * a21;
    const double c01 = a12 * a20 - a10 * a22;
    const double c02 = a10 * a21 - a11 * a20;

    const double determinant =
        a00 * c00 + a01 * c01 + a02 * c02;

    if (!std::isfinite(determinant) ||
        determinant == 0.0) {
        return false;
    }

    const double reciprocal = 1.0 / determinant;

    inverse[0] = c00 * reciprocal;
    inverse[1] = (a02 * a21 - a01 * a22) * reciprocal;
    inverse[2] = (a01 * a12 - a02 * a11) * reciprocal;

    inverse[3] = c01 * reciprocal;
    inverse[4] = (a00 * a22 - a02 * a20) * reciprocal;
    inverse[5] = (a02 * a10 - a00 * a12) * reciprocal;

    inverse[6] = c02 * reciprocal;
    inverse[7] = (a01 * a20 - a00 * a21) * reciprocal;
    inverse[8] = (a00 * a11 - a01 * a10) * reciprocal;

    for (double value : inverse) {
        if (!std::isfinite(value)) {
            return false;
        }
    }

    return true;
}

} // namespace

bool calculate_kalman_gain(
    const LkfCovariance& predicted,
    const LkfInnovationCovariance& innovation_covariance,
    LkfKalmanGain& gain)
{
    std::array<double, 9> inverse{};

    if (!inverse3x3(innovation_covariance.S, inverse)) {
        return false;
    }

    // K_top = A*S^-1.
    // K_bottom = C^T*S^-1.
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double top = 0.0;
            double bottom = 0.0;

            for (int k = 0; k < 3; ++k) {
                top += predicted.A[r * 3 + k] *
                       inverse[k * 3 + c];

                bottom += predicted.C[k * 3 + r] *
                          inverse[k * 3 + c];
            }

            gain.K[r * 3 + c] = top;
            gain.K[(r + 3) * 3 + c] = bottom;
        }
    }

    for (double value : gain.K) {
        if (!std::isfinite(value)) {
            return false;
        }
    }

    return true;
}

} // namespace kf::lkf::original
