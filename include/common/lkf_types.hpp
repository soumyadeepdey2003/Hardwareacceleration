#pragma once

#include <array>

namespace kf::common {

using Matrix3 = std::array<double, 9>;

struct LkfState {
    // [x, y, z, vx, vy, vz]
    std::array<double, 6> value{};
};

struct LkfCovariance {
    // P = [ A  C  ]
    //     [ C' D  ]
    // A and D are symmetric; C is a general 3x3 matrix.
    Matrix3 A{};
    Matrix3 C{};
    Matrix3 D{};
};

struct LkfMeasurement {
    // Cartesian position measurement [zx, zy, zz].
    std::array<double, 3> position{};
    Matrix3 R{};
};

struct LkfInnovation {
    std::array<double, 3> value{};
};

struct LkfInnovationCovariance {
    Matrix3 S{};
};

} // namespace kf::common

namespace kf::lkf::original {

using kf::common::LkfState;
using kf::common::LkfCovariance;
using kf::common::LkfMeasurement;
using kf::common::LkfInnovation;
using kf::common::LkfInnovationCovariance;

// Stage 1: X_hat(-) = F * X_hat(+)
void predict_state(
    const LkfState& previous,
    double dt,
    LkfState& predicted
);

// Stage 2: P(-) = F * P(+) * F^T + Q
void predict_covariance(
    const LkfCovariance& previous,
    double dt,
    double acceleration_noise_std,
    LkfCovariance& predicted
);

// Stage 3: y = Z - H * X_hat(-)
void calculate_innovation(
    const LkfState& predicted,
    const LkfMeasurement& measurement,
    LkfInnovation& innovation
);

// Stage 4: S = H * P(-) * H^T + R
void calculate_innovation_covariance(
    const LkfCovariance& predicted,
    const LkfMeasurement& measurement,
    LkfInnovationCovariance& innovation_covariance
);

} // namespace kf::lkf::original

namespace kf::common {
struct LkfKalmanGain {
    // 6x3 row-major Kalman gain
    std::array<double, 18> K{};
};
}

namespace kf::lkf::original {
using kf::common::LkfKalmanGain;

// Stage 5
bool calculate_kalman_gain(
    const LkfCovariance& predicted,
    const LkfInnovationCovariance& innovation_covariance,
    LkfKalmanGain& gain
);

// Stage 6
void correct_state(
    const LkfState& predicted,
    const LkfInnovation& innovation,
    const LkfKalmanGain& gain,
    LkfState& corrected
);

// Stage 7
void correct_covariance(
    const LkfCovariance& predicted,
    const LkfMeasurement& measurement,
    const LkfKalmanGain& gain,
    LkfCovariance& corrected
);
}
