#include "scalar_lkf/detail.hpp"
#include <cmath>

namespace scalar_lkf {

bool finite(const reference_lkf::Track& t) {
    for (double v : t.x)
        if (!std::isfinite(v)) return false;

    for (double v : t.P)
        if (!std::isfinite(v)) return false;

    return true;
}

bool inverse_symmetric_3x3(
    const double s[9],
    double inv[9]
) {
    const double a = s[0];
    const double b = s[1];
    const double c = s[2];
    const double d = s[4];
    const double e = s[5];
    const double f = s[8];

    const double c00 = d*f - e*e;
    const double c01 = c*e - b*f;
    const double c02 = b*e - c*d;
    const double c11 = a*f - c*c;
    const double c12 = b*c - a*e;
    const double c22 = a*d - b*b;

    const double determinant =
        a*c00 + b*c01 + c*c02;

    if (!std::isfinite(determinant) ||
        std::abs(determinant) < 1e-14)
        return false;

    const double reciprocal = 1.0 / determinant;

    inv[0] = c00 * reciprocal;
    inv[1] = c01 * reciprocal;
    inv[2] = c02 * reciprocal;

    inv[3] = c01 * reciprocal;
    inv[4] = c11 * reciprocal;
    inv[5] = c12 * reciprocal;

    inv[6] = c02 * reciprocal;
    inv[7] = c12 * reciprocal;
    inv[8] = c22 * reciprocal;

    return true;
}

}