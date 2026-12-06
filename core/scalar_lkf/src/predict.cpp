#include "scalar_lkf/scalar.hpp"
#include "scalar_lkf/detail.hpp"
#include <cmath>

namespace scalar_lkf {

bool predict(
    const Track& input,
    const Parameters& p,
    Track& output
) {
    if (!finite(input) ||
        !std::isfinite(p.dt) ||
        !std::isfinite(p.acceleration_variance) ||
        p.dt <= 0.0 ||
        p.acceleration_variance < 0.0)
        return false;

    Track result = input;

    const double dt = p.dt;
    const double dt2 = dt * dt;
    const double q = p.acceleration_variance;

    // State prediction: position += velocity * dt.
    result.x[0] = input.x[0] + dt * input.x[3];
    result.x[1] = input.x[1] + dt * input.x[4];
    result.x[2] = input.x[2] + dt * input.x[5];

    // Explicit covariance propagation for F = [I dtI; 0 I].
    // This avoids a generic matrix multiplication routine.
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            const double pp = P(input.P, r, c);
            const double pv = P(input.P, r, c + 3);
            const double vp = P(input.P, r + 3, c);
            const double vv = P(input.P, r + 3, c + 3);

            P(result.P, r, c) =
                pp + dt * (pv + vp) + dt2 * vv;

            P(result.P, r, c + 3) =
                pv + dt * vv;

            P(result.P, r + 3, c) =
                vp + dt * vv;

            P(result.P, r + 3, c + 3) = vv;
        }
    }

    const double qpp = q * dt2 * dt2 * 0.25;
    const double qpv = q * dt2 * dt * 0.5;
    const double qvv = q * dt2;

    for (int i = 0; i < 3; ++i) {
        P(result.P, i, i) += qpp;
        P(result.P, i, i + 3) += qpv;
        P(result.P, i + 3, i) += qpv;
        P(result.P, i + 3, i + 3) += qvv;
    }

    if (!finite(result))
        return false;

    output = result;
    return true;
}

}