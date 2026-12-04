#pragma once

#include <cstddef>

namespace kf::common {

inline constexpr std::size_t kStateDimension = 6;
inline constexpr std::size_t kPositionDimension = 3;
inline constexpr std::size_t kMeasurementDimension = 3;
inline constexpr std::size_t kCovarianceBlockSize = 9;
inline constexpr std::size_t kKalmanGainSize = 18;

inline constexpr double kDefaultPivotTolerance = 1.0e-12;
inline constexpr double kDefaultSymmetryTolerance = 1.0e-10;

} // namespace kf::common
