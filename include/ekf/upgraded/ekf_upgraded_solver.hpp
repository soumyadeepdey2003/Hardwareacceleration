#pragma once

#include "ekf/ekf_types.hpp"

namespace kf::ekf::upgraded {

enum class GainSolverMethod {
    Identity,
    Diagonal,
    BlockDiagonal,
    Triangular,
    Cholesky,
    GeneralPivoted
};

struct GainSolverResult {
    GainSolverMethod method = GainSolverMethod::GeneralPivoted;
    bool success = false;
};

}
