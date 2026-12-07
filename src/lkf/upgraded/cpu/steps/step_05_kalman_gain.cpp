#include "lkf/upgraded/steps/step_05_kalman_gain.hpp"
#include <cmath>

namespace kf::lkf::upgraded {
namespace {

constexpr double kEps = 1e-12;
constexpr double kPivotMin = 1e-14;

inline bool is_zero(double v) { return std::abs(v) <= kEps; }
inline bool is_one(double v) { return std::abs(v - 1.0) <= kEps; }

inline bool solve_cholesky_3x3(const Mat3& S, const double B[3][6], double X[3][6]) {
    if (S[0] <= kPivotMin) return false;
    const double l00 = std::sqrt(S[0]);
    const double inv_l00 = 1.0 / l00;
    const double l10 = S[3] * inv_l00;
    const double l20 = S[6] * inv_l00;

    const double d11 = S[4] - l10 * l10;
    if (d11 <= kPivotMin) return false;
    const double l11 = std::sqrt(d11);
    const double inv_l11 = 1.0 / l11;
    const double l21 = (S[7] - l20 * l10) * inv_l11;

    const double d22 = S[8] - l20 * l20 - l21 * l21;
    if (d22 <= kPivotMin) return false;
    const double l22 = std::sqrt(d22);
    const double inv_l22 = 1.0 / l22;

    for (int col = 0; col < 6; ++col) {
        const double y0 = B[0][col] * inv_l00;
        const double y1 = (B[1][col] - l10 * y0) * inv_l11;
        const double y2 = (B[2][col] - l20 * y0 - l21 * y1) * inv_l22;

        const double x2 = y2 * inv_l22;
        const double x1 = (y1 - l21 * x2) * inv_l11;
        const double x0 = (y0 - l10 * x1 - l20 * x2) * inv_l00;

        if (!std::isfinite(x0) || !std::isfinite(x1) || !std::isfinite(x2))
            return false;

        X[0][col] = x0;
        X[1][col] = x1;
        X[2][col] = x2;
    }
    return true;
}

inline bool solve_gauss_jordan_3x3(const Mat3& S, const double B[3][6], double X[3][6]) {
    double aug[3][9]{};
    for (int r = 0; r < 3; ++r) {
        aug[r][0] = S[3 * r + 0];
        aug[r][1] = S[3 * r + 1];
        aug[r][2] = S[3 * r + 2];
        for (int c = 0; c < 6; ++c)
            aug[r][3 + c] = B[r][c];
    }

    for (int p = 0; p < 3; ++p) {
        int piv = p;
        double best = std::abs(aug[p][p]);
        for (int r = p + 1; r < 3; ++r) {
            const double cand = std::abs(aug[r][p]);
            if (cand > best) { best = cand; piv = r; }
        }
        if (!std::isfinite(best) || best <= kPivotMin) return false;
        if (piv != p) {
            for (int c = p; c < 9; ++c) {
                const double t = aug[p][c];
                aug[p][c] = aug[piv][c];
                aug[piv][c] = t;
            }
        }
        const double inv_piv = 1.0 / aug[p][p];
        for (int c = p; c < 9; ++c)
            aug[p][c] *= inv_piv;
        for (int r = 0; r < 3; ++r) {
            if (r == p) continue;
            const double f = aug[r][p];
            if (f != 0.0) {
                for (int c = p; c < 9; ++c)
                    aug[r][c] -= f * aug[p][c];
            }
        }
    }

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 6; ++c) {
            if (!std::isfinite(aug[r][3 + c])) return false;
            X[r][c] = aug[r][3 + c];
        }
    }
    return true;
}

} // namespace

bool calculate_kalman_gain(const Covariance& p, const InnovationCovariance& s, KalmanGain& k) {
    const Mat3& S = s.S;
    for (double v : S) if (!std::isfinite(v)) return false;

    // Build RHS B = [A^T, C] = [A, C] (since A is symmetric), 3x6
    double B[3][6]{};
    for (int r = 0; r < 3; ++r) {
        B[r][0] = p.A[3 * r + 0];
        B[r][1] = p.A[3 * r + 1];
        B[r][2] = p.A[3 * r + 2];
        B[r][3] = p.C[3 * r + 0];
        B[r][4] = p.C[3 * r + 1];
        B[r][5] = p.C[3 * r + 2];
    }

    double X[3][6]{};
    const bool off_01 = is_zero(S[1]) && is_zero(S[3]);
    const bool off_02 = is_zero(S[2]) && is_zero(S[6]);
    const bool off_12 = is_zero(S[5]) && is_zero(S[7]);

    if (off_01 && off_02 && off_12) {
        // Case 1: Identity
        if (is_one(S[0]) && is_one(S[4]) && is_one(S[8])) {
            for (int r = 0; r < 3; ++r)
                for (int c = 0; c < 6; ++c)
                    X[r][c] = B[r][c];
        } else {
            // Case 2: Diagonal (scalar reciprocals rho1, rho2, rho3)
            if (std::abs(S[0]) <= kPivotMin || std::abs(S[4]) <= kPivotMin || std::abs(S[8]) <= kPivotMin)
                return false;
            const double rho0 = 1.0 / S[0];
            const double rho1 = 1.0 / S[4];
            const double rho2 = 1.0 / S[8];
            for (int c = 0; c < 6; ++c) {
                X[0][c] = B[0][c] * rho0;
                X[1][c] = B[1][c] * rho1;
                X[2][c] = B[2][c] * rho2;
            }
        }
    } else if (off_02 && off_12) {
        // Case 3: Block-diagonal (2x2 top-left + 1x1 bottom-right)
        const double det2 = S[0] * S[4] - S[1] * S[3];
        if (std::abs(det2) <= kPivotMin || std::abs(S[8]) <= kPivotMin) return false;
        const double inv_det2 = 1.0 / det2;
        const double rho2 = 1.0 / S[8];
        for (int c = 0; c < 6; ++c) {
            X[0][c] = (S[4] * B[0][c] - S[1] * B[1][c]) * inv_det2;
            X[1][c] = (-S[3] * B[0][c] + S[0] * B[1][c]) * inv_det2;
            X[2][c] = B[2][c] * rho2;
        }
    } else if (is_zero(S[3]) && is_zero(S[6]) && is_zero(S[7])) {
        // Case 4a: Upper triangular
        if (std::abs(S[0]) <= kPivotMin || std::abs(S[4]) <= kPivotMin || std::abs(S[8]) <= kPivotMin)
            return false;
        const double r0 = 1.0 / S[0], r1 = 1.0 / S[4], r2 = 1.0 / S[8];
        for (int c = 0; c < 6; ++c) {
            X[2][c] = B[2][c] * r2;
            X[1][c] = (B[1][c] - S[5] * X[2][c]) * r1;
            X[0][c] = (B[0][c] - S[1] * X[1][c] - S[2] * X[2][c]) * r0;
        }
    } else if (is_zero(S[1]) && is_zero(S[2]) && is_zero(S[5])) {
        // Case 4b: Lower triangular
        if (std::abs(S[0]) <= kPivotMin || std::abs(S[4]) <= kPivotMin || std::abs(S[8]) <= kPivotMin)
            return false;
        const double r0 = 1.0 / S[0], r1 = 1.0 / S[4], r2 = 1.0 / S[8];
        for (int c = 0; c < 6; ++c) {
            X[0][c] = B[0][c] * r0;
            X[1][c] = (B[1][c] - S[3] * X[0][c]) * r1;
            X[2][c] = (B[2][c] - S[6] * X[0][c] - S[7] * X[1][c]) * r2;
        }
    } else {
        // Case 5: Symmetric Positive Definite (Cholesky), fallback to Case 6: Pivoted Gauss-Jordan
        const bool sym = is_zero(S[1] - S[3]) && is_zero(S[2] - S[6]) && is_zero(S[5] - S[7]);
        if (!sym || !solve_cholesky_3x3(S, B, X)) {
            if (!solve_gauss_jordan_3x3(S, B, X))
                return false;
        }
    }

    // K = X^T (6x3): U = X[:, 0..2]^T, V = X[:, 3..5]^T
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            k.value[3 * r + c] = X[c][r];
            k.value[9 + 3 * r + c] = X[c][3 + r];
        }
    }
    return true;
}

} // namespace kf::lkf::upgraded
