#include "lkf/lkf_original.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace kf {
namespace lkf {
namespace {

template <std::size_t R, std::size_t K, std::size_t C>
std::array<double, R * C> matrix_multiply(
    const std::array<double, R * K>& A,
    const std::array<double, K * C>& B)
{
    std::array<double, R * C> result{};

    for (std::size_t r = 0; r < R; ++r) {
        for (std::size_t c = 0; c < C; ++c) {
            double sum = 0.0;

            for (std::size_t k = 0; k < K; ++k) {
                sum += A[r * K + k] * B[k * C + c];
            }

            result[r * C + c] = sum;
        }
    }

    return result;
}

template <std::size_t R, std::size_t C>
std::array<double, R * C> transpose(
    const std::array<double, R * C>& A)
{
    std::array<double, R * C> result{};

    for (std::size_t r = 0; r < R; ++r) {
        for (std::size_t c = 0; c < C; ++c) {
            result[c * R + r] = A[r * C + c];
        }
    }

    return result;
}

template <std::size_t N>
bool all_finite(const std::array<double, N>& values)
{
    for (double value : values) {
        if (!std::isfinite(value)) {
            return false;
        }
    }
    return true;
}

// Conventional 3x3 inverse using the adjugate/determinant formula.
// This belongs to the original implementation, not the upgraded solver.
bool inverse_3x3(
    const MeasurementCovariance& A,
    MeasurementCovariance& inverse)
{
    const double a = A[0];
    const double b = A[1];
    const double c = A[2];
    const double d = A[3];
    const double e = A[4];
    const double f = A[5];
    const double g = A[6];
    const double h = A[7];
    const double i = A[8];

    const double c00 = e * i - f * h;
    const double c01 = f * g - d * i;
    const double c02 = d * h - e * g;

    const double determinant =
        a * c00 + b * c01 + c * c02;

    if (!std::isfinite(determinant) || determinant == 0.0) {
        return false;
    }

    const double reciprocal = 1.0 / determinant;

    inverse[0] = c00 * reciprocal;
    inverse[1] = (c * h - b * i) * reciprocal;
    inverse[2] = (b * f - c * e) * reciprocal;

    inverse[3] = c01 * reciprocal;
    inverse[4] = (a * i - c * g) * reciprocal;
    inverse[5] = (c * d - a * f) * reciprocal;

    inverse[6] = c02 * reciprocal;
    inverse[7] = (b * g - a * h) * reciprocal;
    inverse[8] = (a * e - b * d) * reciprocal;

    return all_finite(inverse);
}

bool valid_parameters(const Parameters& p)
{
    if (!std::isfinite(p.dt) ||
        !std::isfinite(p.acceleration_variance) ||
        p.dt < 0.0 ||
        p.acceleration_variance < 0.0) {
        return false;
    }

    return all_finite(p.R);
}

} // namespace

bool original_sequential_step(
    Track& track,
    const Measurement& measurement,
    const Parameters& parameters)
{
    if (!valid_parameters(parameters) ||
        !all_finite(track.x) ||
        !all_finite(track.P)) {
        return false;
    }

    if (measurement.valid && !all_finite(measurement.z)) {
        return false;
    }

    constexpr std::size_t N = STATE_DIM;
    constexpr std::size_t M = MEAS_DIM;

    // Standard constant-velocity state-transition matrix F.
    std::array<double, N * N> F{};

    for (std::size_t i = 0; i < N; ++i) {
        F[i * N + i] = 1.0;
    }

    for (std::size_t axis = 0; axis < 3; ++axis) {
        F[axis * N + axis + 3] = parameters.dt;
    }

    const auto Ft = transpose<N, N>(F);

    // Standard measurement matrix H = [I3 0].
    std::array<double, M * N> H{};

    for (std::size_t i = 0; i < M; ++i) {
        H[i * N + i] = 1.0;
    }

    const auto Ht = transpose<M, N>(H);

    // ---------------------------------------------------------
    // 1. State prediction: x_pred = F * x
    // ---------------------------------------------------------

    StateVector x_pred{};

    for (std::size_t r = 0; r < N; ++r) {
        for (std::size_t c = 0; c < N; ++c) {
            x_pred[r] += F[r * N + c] * track.x[c];
        }
    }

    // ---------------------------------------------------------
    // 2. Covariance prediction: P_pred = F * P * F^T + Q
    // ---------------------------------------------------------

    const auto FP = matrix_multiply<N, N, N>(F, track.P);
    auto P_pred = matrix_multiply<N, N, N>(FP, Ft);

    const double dt = parameters.dt;
    const double dt2 = dt * dt;
    const double dt3 = dt2 * dt;
    const double dt4 = dt2 * dt2;

    const double q_pp =
        parameters.acceleration_variance * dt4 / 4.0;

    const double q_pv =
        parameters.acceleration_variance * dt3 / 2.0;

    const double q_vv =
        parameters.acceleration_variance * dt2;

    // Q = [[q_pp I3, q_pv I3],
    //      [q_pv I3, q_vv I3]]
    for (std::size_t axis = 0; axis < 3; ++axis) {
        P_pred[axis * N + axis] += q_pp;
        P_pred[axis * N + axis + 3] += q_pv;
        P_pred[(axis + 3) * N + axis] += q_pv;
        P_pred[(axis + 3) * N + axis + 3] += q_vv;
    }

    if (!all_finite(x_pred) || !all_finite(P_pred)) {
        return false;
    }

    // A missing measurement means prediction-only processing.
    if (!measurement.valid) {
        track.x = x_pred;
        track.P = P_pred;
        return true;
    }

    // ---------------------------------------------------------
    // 3. Innovation: y = z - H * x_pred
    // ---------------------------------------------------------

    MeasurementVector innovation{};

    for (std::size_t r = 0; r < M; ++r) {
        double predicted_measurement = 0.0;

        for (std::size_t c = 0; c < N; ++c) {
            predicted_measurement +=
                H[r * N + c] * x_pred[c];
        }

        innovation[r] =
            measurement.z[r] - predicted_measurement;
    }

    // ---------------------------------------------------------
    // 4. Innovation covariance: S = H * P_pred * H^T + R
    // ---------------------------------------------------------

    const auto HP = matrix_multiply<M, N, N>(H, P_pred);
    auto S = matrix_multiply<M, N, M>(HP, Ht);

    for (std::size_t i = 0; i < M * M; ++i) {
        S[i] += parameters.R[i];
    }

    // ---------------------------------------------------------
    // 5. Conventional inverse of the innovation covariance
    // ---------------------------------------------------------

    MeasurementCovariance S_inverse{};

    if (!inverse_3x3(S, S_inverse)) {
        return false;
    }

    // ---------------------------------------------------------
    // 6. Kalman gain: K = P_pred * H^T * inverse(S)
    // ---------------------------------------------------------

    const auto PHt =
        matrix_multiply<N, N, M>(P_pred, Ht);

    const auto K =
        matrix_multiply<N, M, M>(PHt, S_inverse);

    // ---------------------------------------------------------
    // 7. State correction: x_new = x_pred + K * innovation
    // ---------------------------------------------------------

    StateVector x_new = x_pred;

    for (std::size_t r = 0; r < N; ++r) {
        double correction = 0.0;

        for (std::size_t c = 0; c < M; ++c) {
            correction += K[r * M + c] * innovation[c];
        }

        x_new[r] += correction;
    }

    // ---------------------------------------------------------
    // 8. Joseph covariance correction:
    //    P_new = (I-KH)P_pred(I-KH)^T + K R K^T
    // ---------------------------------------------------------

    std::array<double, N * N> identity{};

    for (std::size_t i = 0; i < N; ++i) {
        identity[i * N + i] = 1.0;
    }

    const auto KH =
        matrix_multiply<N, M, N>(K, H);

    std::array<double, N * N> I_minus_KH{};

    for (std::size_t i = 0; i < N * N; ++i) {
        I_minus_KH[i] = identity[i] - KH[i];
    }

    const auto AP =
        matrix_multiply<N, N, N>(I_minus_KH, P_pred);

    const auto A_transpose =
        transpose<N, N>(I_minus_KH);

    auto P_new =
        matrix_multiply<N, N, N>(AP, A_transpose);

    const auto KR =
        matrix_multiply<N, M, M>(K, parameters.R);

    const auto Kt =
        transpose<N, M>(K);

    const auto KRKt =
        matrix_multiply<N, M, N>(KR, Kt);

    for (std::size_t i = 0; i < N * N; ++i) {
        P_new[i] += KRKt[i];
    }

    if (!all_finite(x_new) || !all_finite(P_new)) {
        return false;
    }

    // Commit only after the complete update succeeds.
    track.x = x_new;
    track.P = P_new;

    return true;
}

} // namespace lkf
} // namespace kf