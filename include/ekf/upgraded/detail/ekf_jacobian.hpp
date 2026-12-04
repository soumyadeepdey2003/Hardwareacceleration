#pragma once

#include <array>

namespace kf::ekf::upgraded::detail {

template <typename T>
using MeasurementJacobian = std::array<T, 18>;

template <typename T>
inline MeasurementJacobian<T> make_spherical_jacobian(
    T x, T y, T z) noexcept {
    const T r2 = x * x + y * y + z * z;
    const T q = x * x + y * y;

    MeasurementJacobian<T> h{};

    if (r2 <= T{0} || q <= T{0}) {
        return h;
    }

    using std::sqrt;
    const T r = sqrt(r2);
    const T q_sqrt = sqrt(q);

    h[0] = x / r;
    h[1] = y / r;
    h[2] = z / r;

    h[3] = -y / q;
    h[4] =  x / q;

    h[6] = -x * z / (r2 * q_sqrt);
    h[7] = -y * z / (r2 * q_sqrt);
    h[8] =  q_sqrt / r2;

    return h;
}

} // namespace kf::ekf::upgraded::detail
