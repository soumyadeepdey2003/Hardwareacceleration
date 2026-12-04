#include "ekf/original/ekf_original.hpp"
#include <cmath>

namespace kf::ekf::original {

bool correct_covariance(
    const EkfCovariance& predicted,
    const EkfMeasurement& measurement,
    EkfWorkspace& workspace,
    EkfCovariance& corrected)
{
    if (!measurement.valid)
        return false;

    double P[36]{};
    double KH[36]{};
    double M[36]{};
    double MP[36]{};
    double joseph_left[36]{};
    double KR[18]{};
    double joseph_noise[36]{};
    double result[36]{};

    // Expand the block covariance into a full 6x6 matrix.
    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            if (r < 3 && c < 3)
                P[r * 6 + c] = predicted.A[r * 3 + c];
            else if (r < 3 && c >= 3)
                P[r * 6 + c] = predicted.C[r * 3 + (c - 3)];
            else if (r >= 3 && c < 3)
                P[r * 6 + c] = predicted.C[c * 3 + (r - 3)];
            else
                P[r * 6 + c] = predicted.D[(r - 3) * 3 + (c - 3)];
        }
    }

    // M = I - K H.
    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            double value = (r == c) ? 1.0 : 0.0;

            for (int k = 0; k < 3; ++k)
                value -= workspace.gain.K[r * 3 + k] *
                         workspace.H[k * 6 + c];

            M[r * 6 + c] = value;
        }
    }

    // First Joseph term: M P M'.
    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            double value = 0.0;

            for (int k = 0; k < 6; ++k)
                value += M[r * 6 + k] * P[k * 6 + c];

            MP[r * 6 + c] = value;
        }
    }

    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            double value = 0.0;

            for (int k = 0; k < 6; ++k)
                value += MP[r * 6 + k] * M[c * 6 + k];

            joseph_left[r * 6 + c] = value;
        }
    }

    // Second Joseph term: K R K'.
    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 3; ++c) {
            double value = 0.0;

            for (int k = 0; k < 3; ++k)
                value += workspace.gain.K[r * 3 + k] *
                         measurement.R[k * 3 + c];

            KR[r * 3 + c] = value;
        }
    }

    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 6; ++c) {
            double value = 0.0;

            for (int k = 0; k < 3; ++k)
                value += KR[r * 3 + k] *
                         workspace.gain.K[c * 3 + k];

            joseph_noise[r * 6 + c] = value;
            result[r * 6 + c] =
                joseph_left[r * 6 + c] + value;
        }
    }

    // Compress the full matrix back into A, C, D.
    EkfCovariance output{};

    for (int r = 0; r < 3; ++r) {
        for (int c = r; c < 3; ++c) {
            const double a = 0.5 *
                (result[r * 6 + c] + result[c * 6 + r]);

            const double d = 0.5 *
                (result[(r + 3) * 6 + (c + 3)] +
                 result[(c + 3) * 6 + (r + 3)]);

            output.A[r * 3 + c] = a;
            output.A[c * 3 + r] = a;

            output.D[r * 3 + c] = d;
            output.D[c * 3 + r] = d;
        }

        for (int c = 0; c < 3; ++c)
            output.C[r * 3 + c] = result[r * 6 + (c + 3)];
    }

    for (double v : output.A)
        if (!std::isfinite(v)) return false;
    for (double v : output.C)
        if (!std::isfinite(v)) return false;
    for (double v : output.D)
        if (!std::isfinite(v)) return false;

    corrected = output;
    return true;
}

} // namespace kf::ekf::original
