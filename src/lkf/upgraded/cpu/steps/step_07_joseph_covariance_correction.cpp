#include "lkf/upgraded/steps/step_07_joseph_covariance_correction.hpp"

#include <array>

namespace kf::lkf::upgraded {

void correct_covariance(
    const LkfCovariance& predicted,
    const LkfMeasurement& measurement,
    const LkfKalmanGain& gain,
    LkfCovariance& corrected)
{
    LkfCovariance result{};

    std::array<double, 9> M{};
    std::array<double, 9> lambda{};
    std::array<double, 9> eta{};
    std::array<double, 9> e{};
    std::array<double, 9> n{};
    std::array<double, 9> phi{};
    std::array<double, 9> O{};
    std::array<double, 9> J{};

    const auto A = [&](int r, int c) {
        return predicted.A[r * 3 + c];
    };

    const auto C = [&](int r, int c) {
        return predicted.C[r * 3 + c];
    };

    const auto D = [&](int r, int c) {
        return predicted.D[r * 3 + c];
    };

    const auto K = [&](int r, int c) {
        return gain.K[r * 3 + c];
    };

    const auto R = [&](int r, int c) {
        return measurement.R[r * 3 + c];
    };

    // M = I - K_position

    for (int a = 0; a < 3; ++a) {
        for (int b = 0; b < 3; ++b) {

            M[a * 3 + b] =
                (a == b ? 1.0 : 0.0) + (-K(a,b));
        }
    }

    // Retain all seven intermediate quantities.

    for (int a = 0; a < 3; ++a) {
        for (int b = 0; b < 3; ++b) {

            const int index = a * 3 + b;

            double lv = 0.0;
            double ev = C(a,b);
            double nv = 0.0;
            double pv = 0.0;
            double ov = 0.0;
            double jv = 0.0;
            double etav = 0.0;

            for (int k = 0; k < 3; ++k) {

                lv += M[a * 3 + k] * A(k,b);

                etav += K(a,k) * R(k,b);

                ev += -(A(a,k) * K(b + 3,k));

                nv += K(a + 3,k) * A(k,b);

                pv += K(a + 3,k) * R(k,b);

                ov += C(k,a) * K(b + 3,k);

                jv += K(a + 3,k) * C(k,b);
            }

            lambda[index] = lv;
            eta[index] = etav;
            e[index] = ev;
            n[index] = nv;
            phi[index] = pv;
            O[index] = ov;
            J[index] = jv;
        }
    }

    // A(+) symmetric: calculate six unique elements.

    for (int a = 0; a < 3; ++a) {
        for (int b = a; b < 3; ++b) {

            double value = 0.0;

            for (int k = 0; k < 3; ++k) {

                value +=
                    lambda[a * 3 + k] * M[b * 3 + k];

                value +=
                    eta[a * 3 + k] * K(b,k);
            }

            result.A[a * 3 + b] = value;
            result.A[b * 3 + a] = value;
        }
    }

    // C(+) is a general 3x3 matrix.

    for (int a = 0; a < 3; ++a) {
        for (int b = 0; b < 3; ++b) {

            double value = 0.0;

            for (int k = 0; k < 3; ++k) {

                value +=
                    M[a * 3 + k] * e[k * 3 + b];

                value +=
                    eta[a * 3 + k] * K(b + 3,k);
            }

            result.C[a * 3 + b] = value;
        }
    }

    // D(+) symmetric: calculate six unique elements.

    for (int a = 0; a < 3; ++a) {
        for (int b = a; b < 3; ++b) {

            double value = D(a,b);

            for (int k = 0; k < 3; ++k) {

                value +=
                    n[a * 3 + k] * K(b + 3,k);

                value +=
                    -(O[a * 3 + b]);

                value +=
                    -(J[a * 3 + b]);

                value +=
                    phi[a * 3 + k] * K(b + 3,k);
            }

            result.D[a * 3 + b] = value;
            result.D[b * 3 + a] = value;
        }
    }

    corrected = result;
}

}
