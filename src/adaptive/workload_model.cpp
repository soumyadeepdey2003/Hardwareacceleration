#include "adaptive/workload_model.hpp"

#include <cmath>
#include <limits>

namespace kf {
namespace adaptive {

bool WorkloadModel::validate(
    const WorkloadFeatures& workload
) noexcept {

    return workload.valid &&
           workload.track_count > 0 &&
           workload.bytes_per_track > 0 &&
           workload.estimated_operations_per_track > 0 &&
           std::isfinite(workload.update_fraction) &&
           workload.update_fraction >= 0.0 &&
           workload.update_fraction <= 1.0;
}

bool WorkloadModel::calculate(
    std::size_t track_count,
    std::size_t bytes_per_track,
    std::size_t operations_per_track,
    double update_fraction,
    WorkloadFeatures& output
) noexcept {

    output = WorkloadFeatures{};

    if (track_count == 0 ||
        bytes_per_track == 0 ||
        operations_per_track == 0 ||
        !std::isfinite(update_fraction) ||
        update_fraction < 0.0 ||
        update_fraction > 1.0) {
        return false;
    }

    if (track_count >
        std::numeric_limits<std::size_t>::max() / bytes_per_track) {
        return false;
    }

    if (track_count >
        std::numeric_limits<std::size_t>::max() /
        operations_per_track) {
        return false;
    }

    output.track_count = track_count;
    output.bytes_per_track = bytes_per_track;

    output.estimated_operations_per_track =
        operations_per_track;

    output.update_fraction = update_fraction;

    output.total_bytes =
        track_count * bytes_per_track;

    output.estimated_total_operations =
        track_count * operations_per_track;

    output.valid = true;

    return true;
}

WorkloadCategory WorkloadModel::classify(
    const WorkloadFeatures& workload
) noexcept {

    if (!validate(workload)) {
        return WorkloadCategory::UNKNOWN;
    }

    // These are descriptive categories only.
    // They must NOT be used as fixed CPU/GPU switching thresholds.

    if (workload.track_count < 1000) {
        return WorkloadCategory::SMALL;
    }

    if (workload.track_count < 100000) {
        return WorkloadCategory::MEDIUM;
    }

    return WorkloadCategory::LARGE;
}

double WorkloadModel::estimate_active_tracks(
    const WorkloadFeatures& workload
) noexcept {

    if (!validate(workload)) {
        return 0.0;
    }

    return static_cast<double>(workload.track_count) *
           workload.update_fraction;
}

} // namespace adaptive
} // namespace kf
