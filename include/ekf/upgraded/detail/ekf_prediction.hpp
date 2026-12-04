#pragma once

#include <array>

namespace kf::ekf::upgraded::detail {

template <typename T>
inline void predict_constant_velocity6(
    std::array<T, 6>& state, T dt) noexcept {
    state[0] += dt * state[3];
    state[1] += dt * state[4];
    state[2] += dt * state[5];
}

template <typename T>
inline void predict_covariance_blocks(
    std::array<T, 9>& A,
    std::array<T, 9>& C,
    const std::array<T, 9>& D,
    T dt) noexcept {

    const T dt2 = dt * dt;

    for (std::size_t i = 0; i < 9; ++i) {
        A[i] += dt * (C[i] + C[(i % 3) * 3 + i / 3]) + dt2 * D[i];
        C[i] += dt * D[i];
    }
}

} // namespace kf::ekf::upgraded::detail
