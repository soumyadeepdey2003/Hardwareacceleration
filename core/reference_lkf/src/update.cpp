#include "lkf/update.hpp"
#include "lkf/matrix.hpp"
#include <cmath>

namespace reference_lkf {
bool update(const Track& predicted, const Measurement& z,
            const Parameters& p, Track& output) {
    if (!finite(predicted) ||
        !std::isfinite(p.measurement_variance) ||
        p.measurement_variance <= 0)
        return false;

    for (double v : z)
        if (!std::isfinite(v)) return false;

    Matrix3 S{}, Sinv{};

    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) {
            S[i*3+j] = at(predicted.P, i, j);
            if (i == j) S[i*3+j] += p.measurement_variance;
        }

    if (!invert3(S, Sinv)) return false;

    double K[18]{};

    for (int i = 0; i < 6; ++i)
        for (int j = 0; j < 3; ++j)
            for (int k = 0; k < 3; ++k)
                K[i*3+j] += at(predicted.P, i, k) * Sinv[k*3+j];

    Track t = predicted;
    double innovation[3]{};

    for (int i = 0; i < 3; ++i)
        innovation[i] = z[i] - predicted.x[i];

    for (int i = 0; i < 6; ++i)
        for (int j = 0; j < 3; ++j)
            t.x[i] += K[i*3+j] * innovation[j];

    // Joseph form: (I-KH)P(I-KH)^T + KRK^T
    double A[36]{};

    for (int i = 0; i < 6; ++i) {
        A[i*6+i] = 1.0;
        for (int j = 0; j < 3; ++j)
            A[i*6+j] -= K[i*3+j];
    }

    Covariance temp{}, joseph{};

    for (int i = 0; i < 6; ++i)
        for (int j = 0; j < 6; ++j)
            for (int k = 0; k < 6; ++k)
                at(temp,i,j) += A[i*6+k] * at(predicted.P,k,j);

    for (int i = 0; i < 6; ++i)
        for (int j = 0; j < 6; ++j) {
            for (int k = 0; k < 6; ++k)
                at(joseph,i,j) += at(temp,i,k) * A[j*6+k];

            for (int k = 0; k < 3; ++k)
                at(joseph,i,j) += p.measurement_variance *
                                  K[i*3+k] * K[j*3+k];
        }

    t.P = joseph;

    if (!finite(t)) return false;

    output = t;
    return true;
}
}