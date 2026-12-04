#include "lkf/upgraded/steps/step_05_kalman_gain.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace kf::lkf::upgraded {
namespace {

using Matrix3 = std::array<double, 9>;
using RHS = std::array<double, 18>;

bool finite_value(double x)
{
    return std::isfinite(x);
}

bool solve_gain(
    const Matrix3& original,
    const RHS& original_rhs,
    RHS& output)
{
    const double s11 = original[0];
    const double s12 = original[1];
    const double s13 = original[2];
    const double s21 = original[3];
    const double s22 = original[4];
    const double s23 = original[5];
    const double s31 = original[6];
    const double s32 = original[7];
    const double s33 = original[8];

    const double zero = 0.0;
    const double one = 1.0;

    // ------------------------------------------------
    // CASE 1: Identity
    // ------------------------------------------------

    if (s11 == one && s22 == one && s33 == one &&
        s12 == zero && s13 == zero &&
        s21 == zero && s23 == zero &&
        s31 == zero && s32 == zero) {

        output = original_rhs;
        return true;
    }

    // ------------------------------------------------
    // CASE 2: Diagonal
    // ------------------------------------------------

    const bool diagonal =
        s12 == zero && s13 == zero &&
        s21 == zero && s23 == zero &&
        s31 == zero && s32 == zero;

    if (diagonal) {

        if (s11 == zero || s22 == zero || s33 == zero)
            return false;

        const double rho1 = 1.0 / s11;
        const double rho2 = 1.0 / s22;
        const double rho3 = 1.0 / s33;

        for (int j = 0; j < 6; ++j) {
            output[j * 3]     = original_rhs[j * 3] * rho1;
            output[j * 3 + 1] = original_rhs[j * 3 + 1] * rho2;
            output[j * 3 + 2] = original_rhs[j * 3 + 2] * rho3;
        }

        return true;
    }

    // ------------------------------------------------
    // CASE 3: Block diagonal
    // One coupled 2x2 block and one scalar block.
    // ------------------------------------------------

    const int pairs[3][3] = {
        {0, 1, 2},
        {0, 2, 1},
        {1, 2, 0}
    };

    for (const auto& pair : pairs) {

        const int p = pair[0];
        const int q = pair[1];
        const int r = pair[2];

        if (original[p * 3 + r] != zero ||
            original[r * 3 + p] != zero ||
            original[q * 3 + r] != zero ||
            original[r * 3 + q] != zero) {
            continue;
        }

        const double spp = original[p * 3 + p];
        const double spq = original[p * 3 + q];
        const double sqp = original[q * 3 + p];
        const double sqq = original[q * 3 + q];
        const double srr = original[r * 3 + r];

        const double determinant =
            spp * sqq + (-(spq * sqp));

        if (determinant == zero || srr == zero)
            return false;

        const double reciprocal = 1.0 / determinant;
        const double scalar_reciprocal = 1.0 / srr;

        for (int j = 0; j < 6; ++j) {

            const double bp = original_rhs[j * 3 + p];
            const double bq = original_rhs[j * 3 + q];
            const double br = original_rhs[j * 3 + r];

            output[j * 3 + p] =
                (sqq * bp + (-(spq * bq))) * reciprocal;

            output[j * 3 + q] =
                (spp * bq + (-(sqp * bp))) * reciprocal;

            output[j * 3 + r] = br * scalar_reciprocal;
        }

        return true;
    }

    // ------------------------------------------------
    // CASE 4: Triangular
    // ------------------------------------------------

    const bool lower =
        s12 == zero && s13 == zero && s23 == zero;

    const bool upper =
        s21 == zero && s31 == zero && s32 == zero;

    if (lower || upper) {

        if (s11 == zero || s22 == zero || s33 == zero)
            return false;

        const double r1 = 1.0 / s11;
        const double r2 = 1.0 / s22;
        const double r3 = 1.0 / s33;

        for (int j = 0; j < 6; ++j) {

            const double b1 = original_rhs[j * 3];
            const double b2 = original_rhs[j * 3 + 1];
            const double b3 = original_rhs[j * 3 + 2];

            if (lower) {

                const double k1 = b1 * r1;

                const double k2 =
                    (b2 + (-(s21 * k1))) * r2;

                const double k3 =
                    (b3 + (-(s31 * k1)) +
                     (-(s32 * k2))) * r3;

                output[j * 3] = k1;
                output[j * 3 + 1] = k2;
                output[j * 3 + 2] = k3;
            }
            else {

                const double k3 = b3 * r3;

                const double k2 =
                    (b2 + (-(s23 * k3))) * r2;

                const double k1 =
                    (b1 + (-(s12 * k2)) +
                     (-(s13 * k3))) * r1;

                output[j * 3] = k1;
                output[j * 3 + 1] = k2;
                output[j * 3 + 2] = k3;
            }
        }

        return true;
    }

    // ------------------------------------------------
    // CASE 5: Symmetric positive definite.
    // Cholesky factorization.
    // ------------------------------------------------

    const bool symmetric =
        s12 == s21 && s13 == s31 && s23 == s32;

    if (symmetric && s11 > zero) {

        const double l11 = std::sqrt(s11);

        if (!(l11 > zero) || !finite_value(l11))
            return false;

        const double l21 = s21 / l11;
        const double l31 = s31 / l11;

        const double t22 =
            s22 + (-(l21 * l21));

        if (!(t22 > zero))
            goto general_solver;

        const double l22 = std::sqrt(t22);
        const double l32 =
            (s32 + (-(l31 * l21))) / l22;

        const double t33 =
            s33 + (-(l31 * l31)) + (-(l32 * l32));

        if (!(t33 > zero))
            goto general_solver;

        {
            const double l33 = std::sqrt(t33);

            if (!finite_value(l33) || l33 == zero)
                goto general_solver;

            RHS candidate{};

            for (int j = 0; j < 6; ++j) {

                const double b1 = original_rhs[j * 3];
                const double b2 = original_rhs[j * 3 + 1];
                const double b3 = original_rhs[j * 3 + 2];

                const double w1 = b1 / l11;

                const double w2 =
                    (b2 + (-(l21 * w1))) / l22;

                const double w3 =
                    (b3 + (-(l31 * w1)) +
                     (-(l32 * w2))) / l33;

                const double k3 = w3 / l33;

                const double k2 =
                    (w2 + (-(l32 * k3))) / l22;

                const double k1 =
                    (w1 + (-(l21 * k2)) +
                     (-(l31 * k3))) / l11;

                candidate[j * 3] = k1;
                candidate[j * 3 + 1] = k2;
                candidate[j * 3 + 2] = k3;
            }

            for (double value : candidate) {
                if (!finite_value(value))
                    return false;
            }

            output = candidate;
            return true;
        }
    }

general_solver:

    // ------------------------------------------------
    // CASE 6: General pivoted Gauss-Jordan solver.
    // Mutable coefficient and six-column RHS.
    // ------------------------------------------------

    double a[3][3] = {
        {s11, s12, s13},
        {s21, s22, s23},
        {s31, s32, s33}
    };

    double b[3][6]{};

    for (int row = 0; row < 3; ++row) {
        for (int j = 0; j < 6; ++j) {
            b[row][j] = original_rhs[j * 3 + row];
        }
    }

    for (int k = 0; k < 3; ++k) {

        int pivot = k;
        double maximum = std::abs(a[k][k]);

        for (int row = k + 1; row < 3; ++row) {

            const double candidate =
                std::abs(a[row][k]);

            if (candidate > maximum) {
                maximum = candidate;
                pivot = row;
            }
        }

        if (maximum == zero || !finite_value(maximum))
            return false;

        if (pivot != k) {

            for (int col = 0; col < 3; ++col)
                std::swap(a[k][col], a[pivot][col]);

            for (int j = 0; j < 6; ++j)
                std::swap(b[k][j], b[pivot][j]);
        }

        const double divisor = a[k][k];

        if (divisor == zero || !finite_value(divisor))
            return false;

        const double reciprocal = 1.0 / divisor;

        for (int col = 0; col < 3; ++col)
            a[k][col] *= reciprocal;

        for (int j = 0; j < 6; ++j)
            b[k][j] *= reciprocal;

        for (int row = 0; row < 3; ++row) {

            if (row == k)
                continue;

            const double factor = a[row][k];

            for (int col = 0; col < 3; ++col) {
                a[row][col] +=
                    -(factor * a[k][col]);
            }

            for (int j = 0; j < 6; ++j) {
                b[row][j] +=
                    -(factor * b[k][j]);
            }

            a[row][k] = zero;
        }
    }

    RHS candidate{};

    for (int j = 0; j < 6; ++j) {
        for (int row = 0; row < 3; ++row) {
            candidate[j * 3 + row] = b[row][j];

            if (!finite_value(b[row][j]))
                return false;
        }
    }

    output = candidate;
    return true;
}

} // namespace

bool calculate_kalman_gain(
    const LkfCovariance& predicted,
    const LkfInnovationCovariance& innovation_covariance,
    LkfKalmanGain& gain)
{
    Matrix3 s = innovation_covariance.S;
    RHS rhs{};
    RHS result{};

    // B = [ A(-)  C(-) ]^T in six RHS columns.
    // The original covariance blocks are never modified.

    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {

            rhs[row * 3 + col] =
                predicted.A[row * 3 + col];

            rhs[(row + 3) * 3 + col] =
                predicted.C[row * 3 + col];
        }
    }

    for (double value : s) {
        if (!finite_value(value))
            return false;
    }

    for (double value : rhs) {
        if (!finite_value(value))
            return false;
    }

    if (!solve_gain(s, rhs, result))
        return false;

    LkfKalmanGain candidate{};

    candidate.K = result;

    gain = candidate;
    return true;
}

}
