#include "lkf/original/steps/step_02_covariance_prediction.hpp"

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

} // namespace

void predict_covariance(
    const LkfCovariance& previous,
    double dt,
    double acceleration_noise_std,
    LkfCovariance& predicted)
{
    const Matrix6 p = expand_covariance(previous);

    Matrix6 f{};
    for (int i = 0; i < 6; ++i) {
        f[i * 6 + i] = 1.0;
    }

    for (int axis = 0; axis < 3; ++axis) {
        f[axis * 6 + axis + 3] = dt;
    }

    Matrix6 ft{};
    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            ft[r * 6 + c] = f[c * 6 + r];
        }
    }

    Matrix6 result = multiply6(multiply6(f, p), ft);

    const double noise_variance =
        acceleration_noise_std * acceleration_noise_std;

    const double dt2 = dt * dt;
    const double dt3 = dt2 * dt;
    const double dt4 = dt2 * dt2;

    const double q_position = noise_variance * dt4 / 4.0;
    const double q_cross = noise_variance * dt3 / 2.0;
    const double q_velocity = noise_variance * dt2;

    for (int axis = 0; axis < 3; ++axis) {
        result[axis * 6 + axis] += q_position;
        result[axis * 6 + axis + 3] += q_cross;
        result[(axis + 3) * 6 + axis] += q_cross;
        result[(axis + 3) * 6 + axis + 3] += q_velocity;
    }

    compress_covariance(result, predicted);
}

} // namespace kf::lkf::original
