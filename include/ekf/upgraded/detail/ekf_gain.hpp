#pragma once

#include <array>
#include "ekf_3x3_solve.hpp"

namespace kf::ekf::upgraded::detail {

template <typename T>
inline bool compute_gain_column(
    const std::array<T, 9>& cross_covariance,
    const std::array<T, 9>& innovation_covariance,
    std::size_t column,
    std::array<T, 3>& result) noexcept {

    const std::array<T, 3> rhs{
        cross_covariance[column],
        cross_covariance[3 + column],
        cross_covariance[6 + column]
    };

    return solve3x3(innovation_covariance, rhs, result);
}

} // namespace kf::ekf::upgraded::detail
