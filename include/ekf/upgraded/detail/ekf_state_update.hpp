#pragma once

#include <array>

namespace kf::ekf::upgraded::detail {

template <typename T>
inline void correct_state6(
    std::array<T, 6>& state,
    const std::array<T, 18>& gain,
    const std::array<T, 3>& innovation) noexcept {

    for (std::size_t r = 0; r < 6; ++r) {
        T correction = T{0};
        for (std::size_t c = 0; c < 3; ++c)
            correction += gain[r * 3 + c] * innovation[c];
        state[r] += correction;
    }
}

} // namespace kf::ekf::upgraded::detail
