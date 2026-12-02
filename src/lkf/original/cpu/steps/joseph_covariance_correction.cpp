#include "common/lkf_types.hpp"

namespace kf::lkf::original {
namespace {

constexpr int index(int r, int c) {
    return r * 6 + c;
}

void reconstruct(
    const double* P,
    LkfCovariance& result
) {
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            result.A[i * 3 + j] = 0.5 *
                (P[index(i,j)] + P[index(j,i)]);

            result.C[i * 3 + j] =
                P[index(i,j+3)];

            result.D[i * 3 + j] = 0.5 *
                (P[index(i+3,j+3)] +
                 P[index(j+3,i+3)]);
        }
    }
}

} // namespace

void correct_covariance(
    const LkfCovariance& predicted,
    const LkfMeasurement& measurement,
    const LkfKalmanGain& gain,
    LkfCovariance& corrected
) {
    double P[36]{};
    double K[18]{};
    double M[36]{};
    double MP[36]{};
    double joseph_left[36]{};
    double KR[18]{};
    double KRKT[36]{};

    // Reconstruct full predicted covariance.
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            P[index(i,j)] = predicted.A[i * 3 + j];
            P[index(i,j+3)] = predicted.C[i * 3 + j];
            P[index(i+3,j)] = predicted.C[j * 3 + i];
            P[index(i+3,j+3)] = predicted.D[i * 3 + j];
        }
    }

    for (int i = 0; i < 18; ++i)
        K[i] = gain.K[i];

    // M = I - K*H, H = [I3 0].
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 6; ++j) {
            const double identity = (i == j) ? 1.0 : 0.0;
            const double kh = (j < 3) ? K[i * 3 + j] : 0.0;
            M[index(i,j)] = identity - kh;
        }
    }

    // MP = M*P.
    for (int i = 0; i < 6; ++i)
        for (int j = 0; j < 6; ++j)
            for (int k = 0; k < 6; ++k)
                MP[index(i,j)] +=
                    M[index(i,k)] * P[index(k,j)];

    // Joseph first term: M*P*M^T.
    for (int i = 0; i < 6; ++i)
        for (int j = 0; j < 6; ++j)
            for (int k = 0; k < 6; ++k)
                joseph_left[index(i,j)] +=
                    MP[index(i,k)] * M[index(j,k)];

    // KR = K*R.
    for (int i = 0; i < 6; ++i)
        for (int j = 0; j < 3; ++j)
            for (int k = 0; k < 3; ++k)
                KR[i * 3 + j] +=
                    K[i * 3 + k] * measurement.R[k * 3 + j];

    // KRKT = K*R*K^T.
    for (int i = 0; i < 6; ++i)
        for (int j = 0; j < 6; ++j)
            for (int k = 0; k < 3; ++k)
                KRKT[index(i,j)] +=
                    KR[i * 3 + k] * K[j * 3 + k];

    // P(+) = (I-KH)P-(I-KH)^T + KRK^T.
    double posterior[36]{};

    for (int i = 0; i < 36; ++i)
        posterior[i] = joseph_left[i] + KRKT[i];

    reconstruct(posterior, corrected);
}

} // namespace kf::lkf::original
