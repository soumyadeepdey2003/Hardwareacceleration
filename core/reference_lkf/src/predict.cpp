#include "lkf/predict.hpp"
#include "lkf/matrix.hpp"
#include <cmath>

namespace reference_lkf {
bool predict(const Track& input, const Parameters& p, Track& output) {
    if (!finite(input) || !std::isfinite(p.dt) ||
        !std::isfinite(p.acceleration_variance) ||
        p.dt <= 0 || p.acceleration_variance < 0)
        return false;

    Track t = input;
    const double dt = p.dt;
    const double q = p.acceleration_variance;

    for (int i = 0; i < 3; ++i)
        t.x[i] += dt * t.x[i + 3];

    Covariance FPF{};

    for (int i = 0; i < 6; ++i)
        for (int j = 0; j < 6; ++j) {
            double value = at(input.P, i, j);

            if (i < 3) value += dt * at(input.P, i + 3, j);
            if (j < 3) value += dt * at(input.P, i, j + 3);
            if (i < 3 && j < 3)
                value += dt * dt * at(input.P, i + 3, j + 3);

            at(FPF, i, j) = value;
        }

    const double qpp = q * dt * dt * dt * dt / 4.0;
    const double qpv = q * dt * dt * dt / 2.0;
    const double qvv = q * dt * dt;

    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) {
            if (i == j) {
                at(FPF, i, j) += qpp;
                at(FPF, i + 3, j + 3) += qvv;
            }
            if (i == j) {
                at(FPF, i, j + 3) += qpv;
                at(FPF, i + 3, j) += qpv;
            }
        }

    t.P = FPF;
    if (!finite(t)) return false;
    output = t;
    return true;
}
}