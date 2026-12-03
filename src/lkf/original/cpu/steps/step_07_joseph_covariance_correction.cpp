#include "lkf/original/steps/step_07_joseph_covariance_correction.hpp"

#include <array>

namespace kf::lkf::original {
namespace {

using Matrix6 = std::array<double, 36>;

Matrix6 expand_covariance(const LkfCovariance& p)
{
    Matrix6 result{};

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            result[r * 6 + c] = p.A[r * 3 + c];
            result[r * 6 + c + 3] = p.C[r * 3 + c];
            result[(r + 3) * 6 + c] = p.C[c * 3 + r];
            result[(r + 3) * 6 + c + 3] = p.D[r * 3 + c];
        }
    }

    return result;
}

Matrix6 multiply6(const Matrix6& a, const Matrix6& b)
{
    Matrix6 result{};

    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            double sum = 0.0;

            for (int k = 0; k < 6; ++k) {
                sum += a[r * 6 + k] * b[k * 6 + c];
            }

            result[r * 6 + c] = sum;
        }
    }

    return result;
}

void compress_covariance(const Matrix6& p, LkfCovariance& result)
{
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            result.A[r * 3 + c] =
                0.5 * (p[r * 6 + c] + p[c * 6 + r]);

            result.C[r * 3 + c] = p[r * 6 + c + 3];

            result.D[r * 3 + c] =
                0.5 * (p[(r + 3) * 6 + c + 3] +
                       p[(c + 3) * 6 + r + 3]);
        }
    }
}

} // namespace

void correct_covariance(
    const LkfCovariance& predicted,
    const LkfMeasurement& measurement,
    const LkfKalmanGain& gain,
    LkfCovariance& corrected)
{
    const Matrix6 p = expand_covariance(predicted);

    // G = I - K*H, where H = [I3 0].
    Matrix6 g{};

    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            const double identity = (r == c) ? 1.0 : 0.0;

            if (c < 3) {
                g[r * 6 + c] =
                    identity - gain.K[r * 3 + c];
            }
            else {
                g[r * 6 + c] = identity;
            }
        }
    }

    Matrix6 gt{};
    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            gt[r * 6 + c] = g[c * 6 + r];
        }
    }

    // First Joseph term: G*P*G^T.
    Matrix6 result = multiply6(multiply6(g, p), gt);

    // Second Joseph term: K*R*K^T.
    std::array<double, 18> kr{};

    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 3; ++c) {
            double sum = 0.0;

            for (int k = 0; k < 3; ++k) {
                sum += gain.K[r * 3 + k] *
                       measurement.R[k * 3 + c];
            }

            kr[r * 3 + c] = sum;
        }
    }

    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            double sum = 0.0;

            for (int k = 0; k < 3; ++k) {
                sum += kr[r * 3 + k] *
                       gain.K[c * 3 + k];
            }

            result[r * 6 + c] += sum;
        }
    }

    compress_covariance(result, corrected);
}

} // namespace kf::lkf::original
