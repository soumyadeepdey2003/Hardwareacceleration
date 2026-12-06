#include "scalar_lkf/scalar.hpp"
#include "scalar_lkf/detail.hpp"
#include <cmath>

namespace scalar_lkf {

bool update(
    const Track& predicted,
    const Measurement& z,
    const Parameters& p,
    Track& output
) {
    if (!finite(predicted) ||
        !std::isfinite(p.measurement_variance) ||
        p.measurement_variance <= 0.0)
        return false;

    for (double value : z)
        if (!std::isfinite(value)) return false;

    // Innovation covariance S = P_position + R.
    double s[9];

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            s[r * 3 + c] = P(predicted.P, r, c);

            if (r == c)
                s[r * 3 + c] += p.measurement_variance;
        }
    }

    double sinv[9]{};

    if (!inverse_symmetric_3x3(s, sinv))
        return false;

    // Innovation.
    const double y0 = z[0] - predicted.x[0];
    const double y1 = z[1] - predicted.x[1];
    const double y2 = z[2] - predicted.x[2];

    // Explicit gain calculation K = P H^T S^-1.
    double k[18]{};

    for (int r = 0; r < 6; ++r) {
        const double p0 = P(predicted.P, r, 0);
        const double p1 = P(predicted.P, r, 1);
        const double p2 = P(predicted.P, r, 2);

        for (int c = 0; c < 3; ++c) {
            k[r * 3 + c] =
                p0 * sinv[c] +
                p1 * sinv[3 + c] +
                p2 * sinv[6 + c];
        }
    }

    Track result = predicted;

    for (int r = 0; r < 6; ++r) {
        result.x[r] +=
            k[r * 3] * y0 +
            k[r * 3 + 1] * y1 +
            k[r * 3 + 2] * y2;
    }

    // Joseph covariance update.
    // A = I - KH.
    double a[36]{};

    for (int r = 0; r < 6; ++r) {
        a[r * 6 + r] = 1.0;

        for (int c = 0; c < 3; ++c)
            a[r * 6 + c] -= k[r * 3 + c];
    }

    double temp[36]{};
    double covariance[36]{};

    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            for (int j = 0; j < 6; ++j)
                temp[r * 6 + c] +=
                    a[r * 6 + j] * P(predicted.P, j, c);
        }
    }

    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            for (int j = 0; j < 6; ++j)
                covariance[r * 6 + c] +=
                    temp[r * 6 + j] * a[c * 6 + j];

            covariance[r * 6 + c] +=
                p.measurement_variance *
                (
                    k[r * 3] * k[c * 3] +
                    k[r * 3 + 1] * k[c * 3 + 1] +
                    k[r * 3 + 2] * k[c * 3 + 2]
                );
        }
    }

    for (int i = 0; i < 36; ++i)
        result.P[i] = covariance[i];

    if (!finite(result))
        return false;

    output = result;
    return true;
}

}