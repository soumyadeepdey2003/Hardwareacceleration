#include <cmath>
#include <cstddef>

namespace lkf_ekf::ekf::upgraded {

struct ScalarTrack {
    double x[6]{};
    double A[9]{};
    double C[9]{};
    double D[9]{};
};

void predict_state_scalar(ScalarTrack& t, double dt)
{
    t.x[0] += dt * t.x[3];
    t.x[1] += dt * t.x[4];
    t.x[2] += dt * t.x[5];
}

// Covariance blocks must be updated using the exact
// block equations from the approved thesis formulation.
// A and D are symmetric; C is not assumed symmetric.

bool validate_track(const ScalarTrack& t)
{
    for (double value : t.x)
        if (!std::isfinite(value))
            return false;

    return true;
}

} // namespace lkf_ekf::ekf::upgraded
