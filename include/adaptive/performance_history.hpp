#ifndef KF_ADAPTIVE_PERFORMANCE_HISTORY_HPP
#define KF_ADAPTIVE_PERFORMANCE_HISTORY_HPP

#include "adaptive/adaptive_types.hpp"

#include <cstddef>
#include <mutex>
#include <vector>

namespace kf {
namespace adaptive {

class PerformanceHistory {
public:

    explicit PerformanceHistory(
        std::size_t maximum_observations = 10000
    );

    bool record(
        const PerformanceObservation& observation
    );

    std::vector<PerformanceObservation> get_history(
        ExecutionDevice device
    ) const;

    bool latest(
        ExecutionDevice device,
        PerformanceObservation& output
    ) const;

    std::size_t size() const;

    void clear();

private:

    std::size_t maximum_observations_;

    mutable std::mutex mutex_;

    std::vector<PerformanceObservation> observations_;
};

} // namespace adaptive
} // namespace kf

#endif
