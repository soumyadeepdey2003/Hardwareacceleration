#pragma once

#include <array>
#include <cstddef>

namespace kf::ekf::upgraded::detail {

template <typename T>
using Matrix3 = std::array<T, 9>;

template <typename T>
inline Matrix3<T> multiply3(
    const Matrix3<T>& a, const Matrix3<T>& b) noexcept {
    Matrix3<T> out{};

    for (std::size_t r = 0; r < 3; ++r)
        for (std::size_t c = 0; c < 3; ++c)
            for (std::size_t k = 0; k < 3; ++k)
                out[r * 3 + c] += a[r * 3 + k] * b[k * 3 + c];

    return out;
}

template <typename T>
inline Matrix3<T> transpose3(const Matrix3<T>& a) noexcept {
    return {
        a[0], a[3], a[6],
        a[1], a[4], a[7],
        a[2], a[5], a[8]
    };
}

template <typename T>
inline Matrix3<T> add3(
    const Matrix3<T>& a, const Matrix3<T>& b) noexcept {
    Matrix3<T> out{};
    for (std::size_t i = 0; i < 9; ++i)
        out[i] = a[i] + b[i];
    return out;
}

} // namespace kf::ekf::upgraded::detail
