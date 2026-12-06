#include "lkf/matrix.hpp"
#include <cmath>

namespace reference_lkf {
double& at(Covariance& a, int r, int c) {
    return a[r * 6 + c];
}

double at(const Covariance& a, int r, int c) {
    return a[r * 6 + c];
}

bool finite(const Track& t) {
    for (double v : t.x)
        if (!std::isfinite(v)) return false;
    for (double v : t.P)
        if (!std::isfinite(v)) return false;
    return true;
}

bool invert3(const Matrix3& a, Matrix3& inverse) {
    const double d =
        a[0]*(a[4]*a[8]-a[5]*a[7])
      - a[1]*(a[3]*a[8]-a[5]*a[6])
      + a[2]*(a[3]*a[7]-a[4]*a[6]);

    if (!std::isfinite(d) || std::abs(d) < 1e-14)
        return false;

    Matrix3 t = {
        a[4]*a[8]-a[5]*a[7],
        a[2]*a[7]-a[1]*a[8],
        a[1]*a[5]-a[2]*a[4],
        a[5]*a[6]-a[3]*a[8],
        a[0]*a[8]-a[2]*a[6],
        a[2]*a[3]-a[0]*a[5],
        a[3]*a[7]-a[4]*a[6],
        a[1]*a[6]-a[0]*a[7],
        a[0]*a[4]-a[1]*a[3]
    };

    for (int i = 0; i < 9; ++i)
        inverse[i] = t[i] / d;

    return true;
}
}