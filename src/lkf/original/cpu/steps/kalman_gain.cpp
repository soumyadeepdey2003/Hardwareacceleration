#include "common/lkf_types.hpp"
#include <cmath>

namespace kf::lkf::original {
namespace {

constexpr int idx(int r, int c, int n) {
    return r * n + c;
}

bool cholesky(const double* S, double* L) {
    for (int i = 0; i < 9; ++i) L[i] = 0.0;

    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j <= i; ++j) {
            double sum = S[idx(i,j,3)];

            for (int k = 0; k < j; ++k)
                sum -= L[idx(i,k,3)] * L[idx(j,k,3)];

            if (i == j) {
                if (!(sum > 0.0) || !std::isfinite(sum))
                    return false;

                L[idx(i,j,3)] = std::sqrt(sum);
            } else {
                L[idx(i,j,3)] = sum / L[idx(j,j,3)];
            }
        }
    }
    return true;
}

} // namespace

bool calculate_kalman_gain(
    const LkfCovariance& predicted,
    const LkfInnovationCovariance& innovation_covariance,
    LkfKalmanGain& gain
) {
    double L[9]{};

    if (!cholesky(innovation_covariance.S.data(), L))
        return false;

    // B = P(-) * H^T, where H = [I3 0].
    // Solve S * K^T = B^T using forward/back substitution.

    for (int row = 0; row < 6; ++row) {
        for (int rhs = 0; rhs < 3; ++rhs) {
            double b;

            if (row < 3)
                b = predicted.A[rhs * 3 + row];
            else
                b = predicted.C[rhs * 3 + (row - 3)];

            double y[3]{};
            double x[3]{};

            // Forward substitution: L*y = b.
            for (int i = 0; i < 3; ++i) {
                double value = (i == rhs) ? b : 0.0;

                // The right-hand side is constructed below.
                (void)value;
            }

            double bt[3]{};

            if (row < 3) {
                for (int j = 0; j < 3; ++j)
                    bt[j] = predicted.A[row * 3 + j];
            } else {
                for (int j = 0; j < 3; ++j)
                    bt[j] = predicted.C[(row - 3) * 3 + j];
            }

            for (int i = 0; i < 3; ++i) {
                double value = bt[i];
                for (int j = 0; j < i; ++j)
                    value -= L[i * 3 + j] * y[j];
                y[i] = value / L[i * 3 + i];
            }

            // Back substitution: L^T*x = y.
            for (int i = 2; i >= 0; --i) {
                double value = y[i];
                for (int j = i + 1; j < 3; ++j)
                    value -= L[j * 3 + i] * x[j];
                x[i] = value / L[i * 3 + i];
            }

            gain.K[row * 3 + rhs] = x[rhs];
        }
    }

    return true;
}

} // namespace kf::lkf::original
