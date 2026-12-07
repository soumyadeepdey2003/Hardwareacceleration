#include "common/math_utils.hpp"

namespace kf::common {

double l2_norm_3d(const std::array<double, 3>& v) noexcept {
    return std::sqrt(squared_norm(v));
}

double l2_norm_6d(const std::array<double, 6>& v) noexcept {
    return std::sqrt(squared_norm(v));
}

} // namespace kf::common
