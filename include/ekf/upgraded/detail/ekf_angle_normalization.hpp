#pragma once

#include <cmath>

namespace kf::ekf::upgraded::detail {

template <typename T>
inline T normalize_angle(T angle) noexcept {
    using std::atan2;
    using std::cos;
    using std::sin;
    return atan2(sin(angle), cos(angle));
}

} // namespace kf::ekf::upgraded::detail
