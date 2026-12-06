#pragma once
#include <array>

namespace kf::lkf::upgraded {

using Vec3 = std::array<double, 3>;
using Vec6 = std::array<double, 6>;
using Mat3 = std::array<double, 9>;

struct State {
    Vec6 value{};
};

struct Covariance {
    Mat3 A{};
    Mat3 C{};
    Mat3 D{};
};

struct Measurement {
    Vec3 position{};
    Mat3 R{};
};

struct Innovation {
    Vec3 value{};
};

struct InnovationCovariance {
    Mat3 S{};
};

struct KalmanGain {
    std::array<double, 18> value{};
};

struct Parameters {
    double dt = 0.1;
    double acceleration_noise_std = 1.0;
};

struct Track {
    State state{};
    Covariance covariance{};
};

} // namespace kf::lkf::upgraded
