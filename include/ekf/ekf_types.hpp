#pragma once

#include <array>
#include <cstddef>

namespace kf::common {

using EkfMatrix3 = std::array<double, 9>;
using EkfMatrix6 = std::array<double, 36>;
using EkfJacobian = std::array<double, 18>;

struct EkfState {
    // [x, y, z, vx, vy, vz]
    std::array<double, 6> value{};
};

struct EkfCovariance {
    // P = [ A  C  ]
    //     [ C' D  ]
    EkfMatrix3 A{};
    EkfMatrix3 C{};
    EkfMatrix3 D{};
};

struct EkfMeasurement {
    // Spherical measurement [range, azimuth, elevation].
    std::array<double, 3> value{};
    EkfMatrix3 R{};
    bool valid = true;
};

struct EkfPredictedMeasurement {
    std::array<double, 3> value{};
};

struct EkfInnovation {
    std::array<double, 3> value{};
};

struct EkfInnovationCovariance {
    EkfMatrix3 S{};
};

struct EkfKalmanGain {
    // Six rows, three columns.
    std::array<double, 18> K{};
};

struct EkfTrack {
    EkfState state{};
    EkfCovariance covariance{};
};

struct EkfWorkspace {
    double dt2 = 0.0;
    double dt3 = 0.0;
    double dt4 = 0.0;

    double qxy = 0.0;
    double rxy = 0.0;
    double range = 0.0;

    double eta_xy = 0.0;
    double eta_range = 0.0;
    double eta_xy2 = 0.0;
    double eta_range2 = 0.0;
    double eta_range2xy = 0.0;

    EkfPredictedMeasurement predicted_measurement{};
    EkfJacobian H{};

    EkfInnovation innovation{};
    EkfInnovationCovariance innovation_covariance{};
    EkfKalmanGain gain{};
};

} // namespace kf::common
