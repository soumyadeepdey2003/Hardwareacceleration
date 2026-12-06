#pragma once

#include "ekf/ekf_types.hpp"
#include <cmath>

namespace ekf_gpu_test {

inline bool close(double a, double b,
                  double absolute_tolerance = 1.0e-8,
                  double relative_tolerance = 1.0e-7) {
    if (!std::isfinite(a) || !std::isfinite(b))
        return false;

    return std::abs(a - b) <=
        absolute_tolerance +
        relative_tolerance * std::max(std::abs(a), std::abs(b));
}

inline bool close_track(
    const kf::common::EkfTrack& a,
    const kf::common::EkfTrack& b) {

    for (int i = 0; i < 6; ++i)
        if (!close(a.state.value[i], b.state.value[i]))
            return false;

    for (int i = 0; i < 9; ++i) {
        if (!close(a.covariance.A[i], b.covariance.A[i]))
            return false;
        if (!close(a.covariance.C[i], b.covariance.C[i]))
            return false;
        if (!close(a.covariance.D[i], b.covariance.D[i]))
            return false;
    }

    return true;
}

}
