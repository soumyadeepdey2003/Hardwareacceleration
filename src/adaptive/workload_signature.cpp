#include "adaptive/workload_signature.hpp"

#include <cmath>

namespace kf {
namespace adaptive {

bool WorkloadSignatureModel::validate(
    const WorkloadSignature& s
) noexcept {

    return s.valid &&
           s.track_count > 0 &&
           std::isfinite(s.update_fraction) &&
           s.update_fraction >= 0.0 &&
           s.update_fraction <= 1.0;
}

bool WorkloadSignatureModel::compatible(
    const WorkloadSignature& a,
    const WorkloadSignature& b
) noexcept {

    if (!validate(a) || !validate(b))
        return false;

    return a.filter == b.filter &&
           a.algorithm == b.algorithm &&
           a.solver == b.solver &&
           a.gpu_data_resident == b.gpu_data_resident &&
           a.nonlinear_operations_per_track ==
               b.nonlinear_operations_per_track;
}

double WorkloadSignatureModel::workload_ratio(
    const WorkloadSignature& a,
    const WorkloadSignature& b
) noexcept {

    if (!validate(a) || !validate(b))
        return 0.0;

    const double active_a =
        static_cast<double>(a.track_count) *
        a.update_fraction;

    const double active_b =
        static_cast<double>(b.track_count) *
        b.update_fraction;

    if (active_b <= 0.0)
        return 0.0;

    return active_a / active_b;
}

}
}