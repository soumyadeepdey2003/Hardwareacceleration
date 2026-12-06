#pragma once

#include "ekf/ekf_types.hpp"

namespace ekf_gpu_test {

inline kf::common::EkfTrack make_track() {
    kf::common::EkfTrack t{};

    t.state.value = {
        10.0, 5.0, 2.0,
        1.0, 0.5, 0.2
    };

    for (int i = 0; i < 3; ++i) {
        t.covariance.A[i * 3 + i] = 2.0;
        t.covariance.D[i * 3 + i] = 1.0;
    }

    return t;
}

inline kf::common::EkfMeasurement make_measurement() {
    kf::common::EkfMeasurement m{};

    m.value = {
        12.5,
        0.45,
        0.15
    };

    for (int i = 0; i < 3; ++i)
        m.R[i * 3 + i] = 0.05;

    m.valid = true;
    return m;
}

}
