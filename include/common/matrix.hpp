#pragma once

#include <array>
#include <cstddef>
#include <stdexcept>

namespace kf::common {

template <std::size_t Rows, std::size_t Cols>
struct StaticMatrix {
    std::array<double, Rows * Cols> data{};

    constexpr double& operator()(std::size_t row, std::size_t col) {
        return data[row * Cols + col];
    }

    constexpr const double& operator()(
        std::size_t row, std::size_t col
    ) const {
        return data[row * Cols + col];
    }

    constexpr void fill(double value) {
        data.fill(value);
    }

    constexpr double* begin() noexcept {
        return data.data();
    }

    constexpr const double* begin() const noexcept {
        return data.data();
    }

    constexpr double* end() noexcept {
        return data.data() + data.size();
    }

    constexpr const double* end() const noexcept {
        return data.data() + data.size();
    }
};

using Matrix3x3 = StaticMatrix<3, 3>;
using Matrix6x6 = StaticMatrix<6, 6>;
using Matrix6x3 = StaticMatrix<6, 3>;
using Matrix3x6 = StaticMatrix<3, 6>;

} // namespace kf::common
