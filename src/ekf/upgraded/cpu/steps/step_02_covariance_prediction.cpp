#include "ekf/upgraded/ekf_upgraded.hpp"

#include <cmath>

namespace kf::ekf::upgraded {

bool predict_covariance(
    const EkfCovariance& previous,
    double dt,
    double acceleration_noise_std,
    EkfCovariance& predicted)
{
    if (!std::isfinite(dt) ||
        !std::isfinite(acceleration_noise_std) ||
        dt < 0.0 ||
        acceleration_noise_std < 0.0)
        return false;

    const double dt2 = dt * dt;
    const double dt3 = dt2 * dt;
    const double dt4 = dt3 * dt;

    const double sigma2 =
        acceleration_noise_std * acceleration_noise_std;

    const double qpp = sigma2 * dt4 / 4.0;
    const double qpv = sigma2 * dt3 / 2.0;
    const double qvv = sigma2 * dt2;

    EkfCovariance result{};

    // Position covariance A:
    // A- = A + dt(C + C') + dt²D + qpp I

    for (int a = 0; a < 3; ++a) {
        for (int b = a; b < 3; ++b) {
            const int index = a * 3 + b;
            const int transpose_index = b * 3 + a;

            double value =
                previous.A[index]
                + dt * previous.C[index]
                + dt * previous.C[transpose_index]
                + dt2 * previous.D[index];

            if (a == b)
                value += qpp;

            result.A[index] = value;
            result.A[b * 3 + a] = value;
        }
    }

    // Position-velocity covariance:
    // C- = C + dtD + qpv I

    for (int a = 0; a < 3; ++a) {
        for (int b = 0; b < 3; ++b) {
            const int index = a * 3 + b;

            result.C[index] =
                previous.C[index] +
                dt * previous.D[index];

            if (a == b)
                result.C[index] += qpv;
        }
    }

    // Velocity covariance:
    // D- = D + qvv I

    for (int a = 0; a < 3; ++a) {
        for (int b = a; b < 3; ++b) {
            const int index = a * 3 + b;

            double value = previous.D[index];

            if (a == b)
                value += qvv;

            result.D[index] = value;
            result.D[b * 3 + a] = value;
        }
    }

    for (double v : result.A)
        if (!std::isfinite(v)) return false;

    for (double v : result.C)
        if (!std::isfinite(v)) return false;

    for (double v : result.D)
        if (!std::isfinite(v)) return false;

    predicted = result;
    return true;
}

} // namespace kf::ekf::upgraded
