#ifndef KF_ADAPTIVE_WORKLOAD_MODEL_HPP
#define KF_ADAPTIVE_WORKLOAD_MODEL_HPP

#include "adaptive/adaptive_types.hpp"

namespace kf {
namespace adaptive {

class WorkloadModel {
public:

    static bool validate(
        const WorkloadFeatures& workload
    ) noexcept;

    static bool calculate(
        std::size_t track_count,
        std::size_t bytes_per_track,
        std::size_t operations_per_track,
        double update_fraction,
        WorkloadFeatures& output
    ) noexcept;

    static WorkloadCategory classify(
        const WorkloadFeatures& workload
    ) noexcept;

    static double estimate_active_tracks(
        const WorkloadFeatures& workload
    ) noexcept;

};

} // namespace adaptive
} // namespace kf

#endif
