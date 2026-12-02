#ifndef KF_LKF_TYPES_HPP
#define KF_LKF_TYPES_HPP

#include <array>
#include <cstddef>

namespace kf {
namespace lkf {

constexpr std::size_t STATE_DIM = 6;
constexpr std::size_t MEAS_DIM  = 3;

using StateVector = std::array<double, STATE_DIM>;
using Covariance  = std::array<double, STATE_DIM * STATE_DIM>;
using MeasurementVector = std::array<double, MEAS_DIM>;
using MeasurementCovariance = std::array<double, MEAS_DIM * MEAS_DIM>;

struct Track {
    StateVector x{};
    Covariance P{};
};

struct Measurement {
    bool valid = true;
    MeasurementVector z{};
};

struct Parameters {
    double dt = 0.1;
    double acceleration_variance = 1.0;

    MeasurementCovariance R{
        1.0, 0.0, 0.0,
        0.0, 1.0, 0.0,
        0.0, 0.0, 1.0
    };
};

} // namespace lkf
} // namespace kf

#endif