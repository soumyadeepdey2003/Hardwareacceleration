#include "common/numerical_utils.hpp"

namespace kf::common {

bool is_symmetric_3x3(
    const std::array<double, 9>& m,
    double absolute_tolerance,
    double relative_tolerance
) noexcept {
    return approximately_equal(m[1], m[3], absolute_tolerance, relative_tolerance) &&
           approximately_equal(m[2], m[6], absolute_tolerance, relative_tolerance) &&
           approximately_equal(m[5], m[7], absolute_tolerance, relative_tolerance);
}

} // namespace kf::common
