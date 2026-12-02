#include "lkf_original_reference.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace kf {
namespace lkf {
namespace reference {
namespace {

template <std::size_t R, std::size_t K, std::size_t C>
std::array<double, R * C> multiply(
    const std::array<double, R * K>& A,
    const std::array<double, K * C>& B)
{
    std::array<double, R * C> result{};

    for (std::size_t row = 0; row < R; ++row) {
        for (std::size_t col = 0; col < C; ++col) {
            for (std::size_t inner = 0; inner < K; ++inner) {
                result[row * C + col] +=
                    A[row * K + inner] * B[inner * C + col];
            }
        }
    }

    return result;
}

template <std::size_t R, std::size_t C>
std::array<double, C * R> transpose(
    const std::array<double, R * C>& input)
{
    std::array<double, C * R> result{};

    for (std::size_t row = 0; row < R; ++row) {
        for (std::size_t col = 0; col < C; ++col) {
            result[col * R + row] = input[row * C + col];
        }
    }

    return result;
}

template <std::size_t N>
bool finite_array(const std::array<double, N>& values)
{
    for (double value : values) {
        if (!std::isfinite(value)) {
            return false;
        }
    }
    return true;
}

// Independent Gauss-Jordan solver with partial pivoting.
// It does not use the production implementation's 3x3 cofactor inverse.
bool inverse_by_pivoting(
    const MeasurementCovariance& input,
    MeasurementCovariance& inverse)
{
    double augmented[3][6]{};

    for (std::size_t row = 0; row < 3; ++row) {
        for (std::size_t col = 0; col < 3; ++col) {
            augmented[row][col] = input[row * 3 + col];
        }
        augmented[row][row + 3] = 1.0;
    }

    for (std::size_t pivot_col = 0; pivot_col < 3; ++pivot_col) {
        std::size_t pivot_row = pivot_col;
        double largest = std::abs(augmented[pivot_row][pivot_col]);

        for (std::size_t row = pivot_col + 1; row < 3; ++row) {
            const double candidate =
                std::abs(augmented[row][pivot_col]);

            if (candidate > largest) {
                largest = candidate;
                pivot_row = row;
            }
        }

        if (!std::isfinite(largest) || largest <= 1e-14) {
            return false;
        }

        if (pivot_row != pivot_col) {
            for (std::size_t col = 0; col < 6; ++col) {
                std::swap(
                    augmented[pivot_row][col],
                    augmented[pivot_col][col]
                );
            }
        }

        const double pivot = augmented[pivot_col][pivot_col];

        for (std::size_t col = 0; col < 6; ++col) {
            augmented[pivot_col][col] /= pivot;
        }

        for (std::size_t row = 0; row < 3; ++row) {
            if (row == pivot_col) {
                continue;
            }

            const double factor = augmented[row][pivot_col];

            for (std::size_t col = 0; col < 6; ++col) {
                augmented[row][col] -=
                    factor * augmented[pivot_col][col];
            }
        }
    }

    for (std::size_t row = 0; row < 3; ++row) {
        for (std::size_t col = 0; col < 3; ++col) {
            inverse[row * 3 + col] = augmented[row][col + 3];
        }
    }

    return finite_array(inverse);
}

bool valid_inputs(
    const Track& track,
    const Measurement& measurement,
    const Parameters& parameters)
{
    if (!std::isfinite(parameters.dt) ||
        !std::isfinite(parameters.acceleration_variance) ||
        parameters.dt < 0.0 ||
        parameters.acceleration_variance < 0.0) {
        return false;
    }

    if (!finite_array(track.x) || !finite_array(track.P) ||
        !finite_array(parameters.R)) {
        return false;
    }

    if (measurement.valid && !finite_array(measurement.z)) {
        return false;
    }

    return true;
}

} // namespace

bool reference_step(
    Track& track,
    const Measurement& measurement,
    const Parameters& parameters)
{
    if (!valid_inputs(track, measurement, parameters)) {
        return false;
    }

    constexpr std::size_t N = STATE_DIM;
    constexpr std::size_t M = MEAS_DIM;

    // Full state-transition matrix:
    // F = [ I3  dt*I3 ]
    //     [ 0      I3 ]
    std::array<double, N * N> F{};

    for (std::size_t i = 0; i < N; ++i) {
        F[i * N + i] = 1.0;
    }

    for (std::size_t axis = 0; axis < 3; ++axis) {
        F[axis * N + axis + 3] = parameters.dt;
    }

    const auto Ft = transpose<N, N>(F);

    // H = [ I3  0 ]
    std::array<double, M * N> H{};

    for (std::size_t axis = 0; axis < M; ++axis) {
        H[axis * N + axis] = 1.0;
    }

    const auto Ht = transpose<M, N>(H);

    // 1. x(-) = F*x(+)
    StateVector predicted_state =
        multiply<N, N, 1>(F, track.x);

    // 2. P(-) = F*P(+)*F^T + Q
    auto predicted_covariance =
        multiply<N, N, N>(
            multiply<N, N, N>(F, track.P),
            Ft
        );

    const double dt = parameters.dt;
    const double dt2 = dt * dt;
    const double dt3 = dt2 * dt;
    const double dt4 = dt2 * dt2;
    const double acceleration_variance =
        parameters.acceleration_variance;

    const double q_pp = acceleration_variance * dt4 / 4.0;
    const double q_pv = acceleration_variance * dt3 / 2.0;
    const double q_vv = acceleration_variance * dt2;

    // Q = [ q_pp*I3  q_pv*I3 ]
    //     [ q_pv*I3  q_vv*I3 ]
    for (std::size_t axis = 0; axis < 3; ++axis) {
        predicted_covariance[axis * N + axis] += q_pp;
        predicted_covariance[axis * N + axis + 3] += q_pv;
        predicted_covariance[(axis + 3) * N + axis] += q_pv;
        predicted_covariance[(axis + 3) * N + axis + 3] += q_vv;
    }

    if (!finite_array(predicted_state) ||
        !finite_array(predicted_covariance)) {
        return false;
    }

    // Missing measurement: prediction-only update.
    if (!measurement.valid) {
        track.x = predicted_state;
        track.P = predicted_covariance;
        return true;
    }

    // 3. y = z - H*x(-)
    const auto predicted_measurement =
        multiply<M, N, 1>(H, predicted_state);

    MeasurementVector innovation{};

    for (std::size_t i = 0; i < M; ++i) {
        innovation[i] = measurement.z[i] - predicted_measurement[i];
    }

    // 4. S = H*P(-)*H^T + R
    auto innovation_covariance =
        multiply<M, N, M>(
            multiply<M, N, N>(H, predicted_covariance),
            Ht
        );

    for (std::size_t i = 0; i < M * M; ++i) {
        innovation_covariance[i] += parameters.R[i];
    }

    if (!finite_array(innovation_covariance)) {
        return false;
    }

    // 5. S^-1, independently calculated using pivoted elimination.
    MeasurementCovariance innovation_inverse{};

    if (!inverse_by_pivoting(
            innovation_covariance,
            innovation_inverse)) {
        return false;
    }

    // 6. K = P(-)*H^T*S^-1
    const auto PHt =
        multiply<N, N, M>(predicted_covariance, Ht);

    const auto gain =
        multiply<N, M, M>(PHt, innovation_inverse);

    if (!finite_array(gain)) {
        return false;
    }

    // 7. x(+) = x(-) + K*y
    const auto correction =
        multiply<N, M, 1>(gain, innovation);

    StateVector corrected_state = predicted_state;

    for (std::size_t i = 0; i < N; ++i) {
        corrected_state[i] += correction[i];
    }

    // 8. Joseph covariance form:
    // P(+) = (I-KH)P(-)(I-KH)^T + K*R*K^T
    std::array<double, N * N> identity{};

    for (std::size_t i = 0; i < N; ++i) {
        identity[i * N + i] = 1.0;
    }

    const auto KH = multiply<N, M, N>(gain, H);

    std::array<double, N * N> I_minus_KH{};

    for (std::size_t i = 0; i < N * N; ++i) {
        I_minus_KH[i] = identity[i] - KH[i];
    }

    const auto left_product =
        multiply<N, N, N>(
            I_minus_KH,
            predicted_covariance
        );

    const auto I_minus_KHt = transpose<N, N>(I_minus_KH);

    auto corrected_covariance =
        multiply<N, N, N>(
            left_product,
            I_minus_KHt
        );

    const auto KR = multiply<N, M, M>(gain, parameters.R);
    const auto Kt = transpose<N, M>(gain);
    const auto KRKt = multiply<N, M, N>(KR, Kt);

    for (std::size_t i = 0; i < N * N; ++i) {
        corrected_covariance[i] += KRKt[i];
    }

    if (!finite_array(corrected_state) ||
        !finite_array(corrected_covariance)) {
        return false;
    }

    // Commit only after all calculations have succeeded.
    track.x = corrected_state;
    track.P = corrected_covariance;

    return true;
}

} // namespace reference
} // namespace lkf
} // namespace kf