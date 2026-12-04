#pragma once

#include <array>

namespace kf::ekf::upgraded::detail {

template <typename T>
inline std::array<T, 3> innovation3(
    const std::array<T, 3>& measurement,
    const std::array<T, 3>& prediction) noexcept {
    return {
        measurement[0] - prediction[0],
        measurement[1] - prediction[1],
        measurement[2] - prediction[2]
    };
}

} // namespace kf::ekf::upgraded::detail
