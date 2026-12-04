#pragma once

#include <array>
#include <cstddef>

namespace kf::lkf {

inline constexpr std::size_t STATE_DIM = 6;
inline constexpr std::size_t MEASUREMENT_DIM = 3;

using Vector3 = std::array<double, 3>;
using Vector6 = std::array<double, 6>;
using Matrix3 = std::array<double, 9>;

struct State {
    // [x, y, z, vx, vy, vz]
    Vector6 value{};
};

struct Covariance {
    // P = [ A  C  ]
    //     [ C' D  ]
    //
    // A and D are symmetric 3x3 matrices.
    // C is a general 3x3 matrix.

    Matrix3 A{};
    Matrix3 C{};
    Matrix3 D{};
};

struct Measurement {
    Vector3 position{};
    Matrix3 R{};
};

struct Innovation {
    Vector3 value{};
};

struct FilterParameters {
    double dt = 0.0;
    double acceleration_noise_std = 0.0;
};

} // namespace kf::lkf