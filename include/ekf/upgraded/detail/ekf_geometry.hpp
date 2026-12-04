#pragma once

#include <cmath>

namespace kf::ekf::upgraded::detail {

template <typename T>
struct SphericalMeasurement {
    T range{};
    T azimuth{};
    T elevation{};
};

template <typename T>
inline T squared_distance(T x, T y, T z) noexcept {
    return x * x + y * y + z * z;
}

template <typename T>
inline SphericalMeasurement<T> cartesian_to_spherical(
    T x, T y, T z) noexcept {
    const T horizontal_squared = x * x + y * y;
    const T range_squared = horizontal_squared + z * z;

    using std::atan2;
    using std::sqrt;

    return {
        sqrt(range_squared),
        atan2(y, x),
        atan2(z, sqrt(horizontal_squared))
    };
}

} // namespace kf::ekf::upgraded::detail
