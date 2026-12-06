#pragma once
#include <array>
#include <cstddef>

namespace reference_lkf {
constexpr std::size_t N = 6;
constexpr std::size_t M = 3;

using State = std::array<double, N>;
using Measurement = std::array<double, M>;
using Covariance = std::array<double, N * N>;
using Matrix3 = std::array<double, M * M>;

struct Track {
    State x{};
    Covariance P{};
};

struct Parameters {
    double dt = 1.0;
    double acceleration_variance = 1.0;
    double measurement_variance = 1.0;
};

struct Result {
    bool success = false;
    bool measurement_used = false;
    Track track{};
};
}