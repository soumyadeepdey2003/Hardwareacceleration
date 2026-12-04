#pragma once

#include <cmath>

namespace kf::ekf::upgraded::detail {

template <typename T>
inline T square(T value) noexcept {
    return value * value;
}

template <typename T>
inline T reciprocal(T value) noexcept {
    return T{1} / value;
}

template <typename T>
inline T fused_sum(T a, T b, T c) noexcept {
    return (a + b) + c;
}

template <typename T>
inline T clamp_nonnegative(T value) noexcept {
    return value < T{0} ? T{0} : value;
}

} // namespace kf::ekf::upgraded::detail
