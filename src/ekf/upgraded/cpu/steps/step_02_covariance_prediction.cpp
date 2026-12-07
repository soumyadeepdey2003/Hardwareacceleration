#include "ekf/upgraded/steps/step_02_covariance_prediction.hpp"
#include <cmath>
namespace kf::ekf::upgraded {
bool predict_covariance(const Covariance& in, double dt, double sigma, Covariance& out) noexcept {
    if (!std::isfinite(dt) || dt < 0.0 || !std::isfinite(sigma) || sigma < 0.0) return false;
    const double dt2 = dt * dt;
    const double dt3 = dt2 * dt;
    const double dt4 = dt2 * dt2;
    const double q = sigma * sigma;
    const double qpp = q * dt4 * 0.25;
    const double qpv = q * dt3 * 0.5;
    const double qvv = q * dt2;

    for (int r = 0; r < 3; ++r) {
        for (int c = r; c < 3; ++c) {
            const int idx = 3 * r + c;
            const int tidx = 3 * c + r;
            double va = in.A[idx] + dt * (in.C[idx] + in.C[tidx]) + dt2 * in.D[idx];
            double vd = in.D[idx];
            if (r == c) { va += qpp; vd += qvv; }
            out.A[idx] = out.A[tidx] = va;
            out.D[idx] = out.D[tidx] = vd;
        }
        for (int c = 0; c < 3; ++c) {
            const int idx = 3 * r + c;
            double vc = in.C[idx] + dt * in.D[idx];
            if (r == c) vc += qpv;
            out.C[idx] = vc;
        }
    }
    for (int i = 0; i < 9; ++i)
        if (!std::isfinite(out.A[i]) || !std::isfinite(out.C[i]) || !std::isfinite(out.D[i])) return false;
    return true;
}
}
