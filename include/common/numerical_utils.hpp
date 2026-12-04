#pragma once

#include <array>
#include <cmath>
#include <cstddef>

namespace kf::common {

inline bool approximately_equal(
    double a,
    double b,
    double absolute_tolerance = 1.0e-12,
    double relative_tolerance = 1.0e-10
) noexcept {
    if (!std::isfinite(a) || !std::isfinite(b)) {
        return a == b;
    }

    const double difference = std::abs(a - b);
    const double scale = std::max(std::abs(a), std::abs(b));

    return difference <= absolute_tolerance +
                         relative_tolerance * scale;
}

inline bool is_valid_positive(double value) noexcept {
    return std::isfinite(value) && value > 0.0;
}

inline bool is_valid_nonnegative(double value) noexcept {
    return std::isfinite(value) && value >= 0.0;
}

template <std::size_t N>
inline bool has_only_finite_values(
    const std::array<double, N>& values
) noexcept {
    for (const double value : values) {
        if (!std::isfinite(value)) {
            return false;
        }
    }
    return true;
}

} // namespace kf::common
