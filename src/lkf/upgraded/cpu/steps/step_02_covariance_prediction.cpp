#include "lkf/upgraded/steps/step_02_covariance_prediction.hpp"

namespace kf::lkf::upgraded {

void predict_covariance(
    const LkfCovariance& previous,
    double dt,
    double acceleration_variance,
    LkfCovariance& predicted)
{
    LkfCovariance result{};

    const double dt2 = dt * dt;
    const double dt3 = dt2 * dt;
    const double dt4 = dt2 * dt2;

    const double qpp = acceleration_variance * dt4 / 4.0;
    const double qpv = acceleration_variance * dt3 / 2.0;
    const double qvv = acceleration_variance * dt2;

    // A(-) = A + dt(C + C^T) + dt^2 D + qpp I

    for (int r = 0; r < 3; ++r) {
        for (int c = r; c < 3; ++c) {

            const int i = r * 3 + c;
            const int j = c * 3 + r;

            double value =
                previous.A[i] +
                dt * previous.C[i] +
                dt * previous.C[j] +
                dt2 * previous.D[i];

            if (r == c) {
                value += qpp;
            }

            result.A[i] = value;
            result.A[j] = value;
        }
    }

    // C(-) = C + dt D + qpv I

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {

            const int i = r * 3 + c;

            result.C[i] =
                previous.C[i] +
                dt * previous.D[i];

            if (r == c) {
                result.C[i] += qpv;
            }
        }
    }

    // D(-) = D + qvv I

    for (int r = 0; r < 3; ++r) {
        for (int c = r; c < 3; ++c) {

            const int i = r * 3 + c;
            const int j = c * 3 + r;

            double value = previous.D[i];

            if (r == c) {
                value += qvv;
            }

            result.D[i] = value;
            result.D[j] = value;
        }
    }

    predicted = result;
}

}
