#include "ekf/upgraded/ekf_upgraded.hpp"
#include <cmath>

namespace kf::ekf::upgraded {

bool calculate_innovation_covariance(
    const EkfCovariance& predicted,
    const EkfMeasurement& measurement,
    EkfWorkspace& workspace)
{
    if (!measurement.valid)
        return false;

    EkfInnovationCovariance result{};

    // H is 3x6. Its velocity columns are zero.
    // Thus H P H' depends only on the position block A.
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double value = measurement.R[r * 3 + c];

            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3; ++j) {
                    value +=
                        workspace.H[r * 6 + i] *
                        predicted.A[i * 3 + j] *
                        workspace.H[c * 6 + j];
                }
            }

            if (!std::isfinite(value))
                return false;

            result.S[r * 3 + c] = value;
        }
    }

    // Enforce symmetry against floating-point round-off.
    for (int r = 0; r < 3; ++r) {
        for (int c = r + 1; c < 3; ++c) {
            const double v = 0.5 *
                (result.S[r * 3 + c] + result.S[c * 3 + r]);

            result.S[r * 3 + c] = v;
            result.S[c * 3 + r] = v;
        }
    }

    workspace.innovation_covariance = result;
    return true;
}

} // namespace kf::ekf::upgraded
