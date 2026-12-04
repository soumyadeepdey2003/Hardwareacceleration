#include "ekf/original/ekf_original.hpp"
#include <algorithm>
#include <cmath>

namespace kf::ekf::original {

bool calculate_kalman_gain(
    const EkfCovariance& predicted,
    EkfWorkspace& workspace)
{
    // Pivoted Gauss-Jordan inverse of S (3x3).
    double aug[3][6]{};

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c)
            aug[r][c] = workspace.innovation_covariance.S[r * 3 + c];
        aug[r][r + 3] = 1.0;
    }

    for (int p = 0; p < 3; ++p) {
        int pivot_row = p;
        double largest = std::abs(aug[p][p]);

        for (int r = p + 1; r < 3; ++r) {
            const double candidate = std::abs(aug[r][p]);
            if (candidate > largest) {
                largest = candidate;
                pivot_row = r;
            }
        }

        if (!std::isfinite(largest) || largest <= 1.0e-14)
            return false;

        if (pivot_row != p) {
            for (int c = 0; c < 6; ++c)
                std::swap(aug[p][c], aug[pivot_row][c]);
        }

        const double divisor = aug[p][p];
        for (int c = 0; c < 6; ++c)
            aug[p][c] /= divisor;

        for (int r = 0; r < 3; ++r) {
            if (r == p)
                continue;

            const double factor = aug[r][p];
            for (int c = 0; c < 6; ++c)
                aug[r][c] -= factor * aug[p][c];
        }
    }

    double invS[9]{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            invS[r * 3 + c] = aug[r][c + 3];
            if (!std::isfinite(invS[r * 3 + c]))
                return false;
        }
    }

    // P H': P = [A C; C' D], H = [Hpos 0].
    double pht[18]{};

    for (int i = 0; i < 6; ++i) {
        for (int m = 0; m < 3; ++m) {
            double sum = 0.0;

            for (int j = 0; j < 3; ++j) {
                double p_ij;

                if (i < 3) {
                    p_ij = predicted.A[i * 3 + j];
                } else {
                    // Lower-left block of P is C transpose.
                    p_ij = predicted.C[j * 3 + (i - 3)];
                }

                sum += p_ij * workspace.H[m * 6 + j];
            }

            pht[i * 3 + m] = sum;
        }
    }

    EkfKalmanGain result{};

    // K = (P H') S^-1.
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 3; ++j) {
            double sum = 0.0;

            for (int k = 0; k < 3; ++k)
                sum += pht[i * 3 + k] * invS[k * 3 + j];

            if (!std::isfinite(sum))
                return false;

            result.K[i * 3 + j] = sum;
        }
    }

    workspace.gain = result;
    return true;
}

} // namespace kf::ekf::original
