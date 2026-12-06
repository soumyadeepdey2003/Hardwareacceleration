#pragma once

#include "lkf/types.hpp"

namespace scalar_lkf {

inline double& P(reference_lkf::Covariance& p, int r, int c) {
    return p[r * 6 + c];
}

inline double P(const reference_lkf::Covariance& p, int r, int c) {
    return p[r * 6 + c];
}

bool finite(const reference_lkf::Track& track);

bool inverse_symmetric_3x3(
    const double s[9],
    double inverse[9]
);

}