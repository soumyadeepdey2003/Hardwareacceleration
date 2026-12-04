#pragma once

#include <array>

namespace kf::ekf::upgraded::detail {

template <typename T>
struct InitialTrack6 {
    std::array<T, 6> state{};
    std::array<T, 9> position_covariance{};
    std::array<T, 9> velocity_covariance{};
};

template <typename T>
inline InitialTrack6<T> initialize_track6(
    T x, T y, T z, T position_variance, T velocity_variance) noexcept {

    InitialTrack6<T> track{};
    track.state = {x, y, z, T{0}, T{0}, T{0}};

    for (std::size_t i = 0; i < 3; ++i) {
        track.position_covariance[i * 3 + i] = position_variance;
        track.velocity_covariance[i * 3 + i] = velocity_variance;
    }

    return track;
}

} // namespace kf::ekf::upgraded::detail
