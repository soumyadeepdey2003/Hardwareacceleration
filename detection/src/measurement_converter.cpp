#include "measurement_converter.hpp"

#include <cmath>

namespace kf::detection {

std::array<double, 3> MeasurementConverter::pixel_to_cartesian(const Detection2D& det) const noexcept {
    double depth = intrinsics_.default_depth_m;
    if (det.bbox_width > 1.0 && intrinsics_.fx > 0.0 && intrinsics_.target_physical_width_m > 0.0) {
        depth = (intrinsics_.fx * intrinsics_.target_physical_width_m) / det.bbox_width;
    }

    const double x = depth;
    const double y = ((det.u - intrinsics_.cx) / intrinsics_.fx) * depth;
    const double z = ((intrinsics_.cy - det.v) / intrinsics_.fy) * depth;
    return {x, y, z};
}

kf::common::LkfMeasurement MeasurementConverter::to_lkf_measurement(
    const Detection2D& det,
    double position_noise_var
) const noexcept {
    kf::common::LkfMeasurement m{};
    m.position = pixel_to_cartesian(det);
    m.R = {
        position_noise_var, 0.0, 0.0,
        0.0, position_noise_var, 0.0,
        0.0, 0.0, position_noise_var
    };
    return m;
}

kf::common::EkfMeasurement MeasurementConverter::to_ekf_measurement(
    const Detection2D& det,
    double range_var,
    double angle_var
) const noexcept {
    const auto xyz = pixel_to_cartesian(det);
    const double horiz = std::hypot(xyz[0], xyz[1]);
    const double range = std::hypot(horiz, xyz[2]);
    const double azimuth = std::atan2(xyz[1], xyz[0]);
    const double elevation = std::atan2(xyz[2], horiz);

    kf::common::EkfMeasurement m{};
    m.valid = true;
    m.value = {range, azimuth, elevation};
    m.R = {
        range_var, 0.0, 0.0,
        0.0, angle_var, 0.0,
        0.0, 0.0, angle_var
    };
    return m;
}

} // namespace kf::detection
