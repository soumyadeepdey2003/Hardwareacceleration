#pragma once

#include <array>
#include "ekf_matrix3_ops.hpp"

namespace kf::ekf::upgraded::detail {

template <typename T>
inline Matrix3<T> joseph_position_covariance3(
    const Matrix3<T>& identity_minus_kh,
    const Matrix3<T>& covariance,
    const Matrix3<T>& gain,
    const Matrix3<T>& measurement_noise) noexcept {

    const auto left = multiply3(identity_minus_kh, covariance);
    const auto first = multiply3(left, transpose3(identity_minus_kh));
    const auto second = multiply3(
        multiply3(gain, measurement_noise), transpose3(gain));

    auto result = add3(first, second);
    symmetrize3(result);
    return result;
}

} // namespace kf::ekf::upgraded::detail
