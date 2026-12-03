#ifndef KF_ADAPTIVE_WORKLOAD_SIGNATURE_HPP
#define KF_ADAPTIVE_WORKLOAD_SIGNATURE_HPP

#include <cstddef>
#include <cstdint>

namespace kf {
namespace adaptive {

enum class FilterType {
    LKF,
    EKF
};

enum class AlgorithmVersion {
    ORIGINAL,
    UPGRADED
};

enum class GainSolver {
    UNKNOWN,
    DIRECT_INVERSE,
    CHOLESKY,
    LDLT,
    GAUSS_JORDAN,
    GENERAL_SOLVER
};

struct WorkloadSignature {
    std::size_t track_count = 0;
    double update_fraction = 1.0;

    FilterType filter = FilterType::LKF;
    AlgorithmVersion algorithm = AlgorithmVersion::ORIGINAL;
    GainSolver solver = GainSolver::UNKNOWN;

    std::size_t nonlinear_operations_per_track = 0;

    bool gpu_data_resident = false;

    bool valid = false;
};

class WorkloadSignatureModel {
public:

    static bool validate(
        const WorkloadSignature& signature
    ) noexcept;

    static bool compatible(
        const WorkloadSignature& a,
        const WorkloadSignature& b
    ) noexcept;

    static double workload_ratio(
        const WorkloadSignature& a,
        const WorkloadSignature& b
    ) noexcept;
};

}
}

#endif