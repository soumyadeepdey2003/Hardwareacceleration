#pragma once

#include <array>

namespace kf::ekf::upgraded::detail {

template <typename T>
struct CovarianceBlocks3D {
    std::array<T, 9> A{};
    std::array<T, 9> C{};
    std::array<T, 9> D{};
};

template <typename T>
inline void symmetrize3(std::array<T, 9>& matrix) noexcept {
    matrix[1] = matrix[3] = (matrix[1] + matrix[3]) / T{2};
    matrix[2] = matrix[6] = (matrix[2] + matrix[6]) / T{2};
    matrix[5] = matrix[7] = (matrix[5] + matrix[7]) / T{2};
}

} // namespace kf::ekf::upgraded::detail
