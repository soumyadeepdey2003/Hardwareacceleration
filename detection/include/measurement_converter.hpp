#pragma once

#include "detector.hpp"
#include "common/lkf_types.hpp"
#include "ekf/ekf_types.hpp"

#include <array>

namespace kf::detection {

struct CameraIntrinsics {
    double fx = 800.0;
    double fy = 800.0;
    double cx = 320.0;
    double cy = 240.0;
    double default_depth_m = 150.0;
    double target_physical_width_m = 1.2;
};

class MeasurementConverter {
public:
    explicit MeasurementConverter(const CameraIntrinsics& intrinsics = {}) noexcept
        : intrinsics_(intrinsics) {}

    std::array<double, 3> pixel_to_cartesian(const Detection2D& det) const noexcept;
    kf::common::LkfMeasurement to_lkf_measurement(
        const Detection2D& det,
        double position_noise_var = 0.25
    ) const noexcept;

    kf::common::EkfMeasurement to_ekf_measurement(
        const Detection2D& det,
        double range_var = 0.5,
        double angle_var = 1.0e-4
    ) const noexcept;

private:
    CameraIntrinsics intrinsics_{};
};

} // namespace kf::detection
