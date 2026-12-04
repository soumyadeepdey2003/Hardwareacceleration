#pragma once

#include <array>
#include <cmath>
#include <cstddef>

namespace kf::common {

template <std::size_t N>
inline double dot(
    const std::array<double, N>& a,
    const std::array<double, N>& b
) noexcept {
    double result = 0.0;
    for (std::size_t i = 0; i < N; ++i) {
        result += a[i] * b[i];
    }
    return result;
}

template <std::size_t N>
inline double squared_norm(
    const std::array<double, N>& value
) noexcept {
    return dot(value, value);
}

inline bool is_finite(double value) noexcept {
    return std::isfinite(value);
}

template <std::size_t N>
inline bool all_finite(
    const std::array<double, N>& values
) noexcept {
    for (double value : values) {
        if (!is_finite(value)) {
            return false;
        }
    }
    return true;
}

inline double clamp(
    double value,
    double lower,
    double upper
) noexcept {
    return value < lower ? lower :
           value > upper ? upper : value;
}

} // namespace kf::common
