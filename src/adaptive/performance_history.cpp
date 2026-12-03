#include "adaptive/performance_history.hpp"

#include <algorithm>
#include <cmath>

namespace kf {
namespace adaptive {

PerformanceHistory::PerformanceHistory(
    std::size_t maximum_observations
)
    : maximum_observations_(
        maximum_observations == 0 ? 1 : maximum_observations
      ) {
}

bool PerformanceHistory::record(
    const PerformanceObservation& observation
) {

    if (!observation.valid ||
        observation.device == ExecutionDevice::UNAVAILABLE ||
        observation.track_count == 0 ||
        !std::isfinite(observation.execution_ms) ||
        !std::isfinite(observation.transfer_ms) ||
        !std::isfinite(observation.kernel_ms) ||
        !std::isfinite(observation.throughput) ||
        observation.execution_ms < 0.0 ||
        observation.transfer_ms < 0.0 ||
        observation.kernel_ms < 0.0 ||
        observation.throughput < 0.0) {
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);

    observations_.push_back(observation);

    if (observations_.size() > maximum_observations_) {

        observations_.erase(
            observations_.begin(),
            observations_.begin() +
            (observations_.size() - maximum_observations_)
        );
    }

    return true;
}

std::vector<PerformanceObservation>
PerformanceHistory::get_history(
    ExecutionDevice device
) const {

    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<PerformanceObservation> result;

    for (const auto& observation : observations_) {

        if (observation.device == device) {
            result.push_back(observation);
        }
    }

    return result;
}

bool PerformanceHistory::latest(
    ExecutionDevice device,
    PerformanceObservation& output
) const {

    std::lock_guard<std::mutex> lock(mutex_);

    for (auto it = observations_.rbegin();
         it != observations_.rend();
         ++it) {

        if (it->device == device) {
            output = *it;
            return true;
        }
    }

    return false;
}

std::size_t PerformanceHistory::size() const {

    std::lock_guard<std::mutex> lock(mutex_);

    return observations_.size();
}

void PerformanceHistory::clear() {

    std::lock_guard<std::mutex> lock(mutex_);

    observations_.clear();
}

} // namespace adaptive
} // namespace kf
