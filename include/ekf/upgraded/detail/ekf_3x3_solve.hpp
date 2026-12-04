#pragma once

#include <array>
#include <cstddef>

namespace kf::ekf::upgraded::detail {

template <typename T>
inline bool solve3x3(
    const std::array<T, 9>& input,
    const std::array<T, 3>& rhs,
    std::array<T, 3>& solution,
    T tolerance = T{1e-12}) noexcept {

    T a[3][4] = {
        {input[0], input[1], input[2], rhs[0]},
        {input[3], input[4], input[5], rhs[1]},
        {input[6], input[7], input[8], rhs[2]}
    };

    for (std::size_t col = 0; col < 3; ++col) {
        std::size_t pivot = col;
        for (std::size_t row = col + 1; row < 3; ++row) {
            if (a[row][col] < T{0} ? -a[row][col] > (a[pivot][col] < T{0} ? -a[pivot][col] : a[pivot][col])
                                  : a[row][col] > (a[pivot][col] < T{0} ? -a[pivot][col] : a[pivot][col])) {
                pivot = row;
            }
        }

        const T pivot_value = a[pivot][col];
        const T magnitude = pivot_value < T{0} ? -pivot_value : pivot_value;
        if (magnitude <= tolerance) return false;

        if (pivot != col) {
            for (std::size_t j = col; j < 4; ++j) {
                const T temp = a[col][j];
                a[col][j] = a[pivot][j];
                a[pivot][j] = temp;
            }
        }

        for (std::size_t j = col + 1; j < 4; ++j)
            a[col][j] /= a[col][col];

        a[col][col] = T{1};

        for (std::size_t row = 0; row < 3; ++row) {
            if (row == col) continue;
            const T factor = a[row][col];
            for (std::size_t j = col + 1; j < 4; ++j)
                a[row][j] -= factor * a[col][j];
            a[row][col] = T{0};
        }
    }

    solution = {a[0][3], a[1][3], a[2][3]};
    return true;
}

} // namespace kf::ekf::upgraded::detail
