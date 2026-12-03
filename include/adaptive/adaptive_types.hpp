#ifndef KF_ADAPTIVE_TYPES_HPP
#define KF_ADAPTIVE_TYPES_HPP

#include <cstddef>
#include <cstdint>

namespace kf {
namespace adaptive {

enum class ExecutionDevice {
    CPU,
    GPU,
    HYBRID,
    UNAVAILABLE
};

enum class WorkloadCategory {
    SMALL,
    MEDIUM,
    LARGE,
    UNKNOWN
};

struct WorkloadFeatures {
    std::size_t track_count = 0;
    std::size_t bytes_per_track = 0;
    std::size_t estimated_operations_per_track = 0;
    double update_fraction = 1.0;

    std::size_t total_bytes = 0;
    std::size_t estimated_total_operations = 0;

    bool valid = false;
};

struct PerformanceObservation {
    ExecutionDevice device = ExecutionDevice::UNAVAILABLE;

    std::size_t track_count = 0;

    double execution_ms = 0.0;
    double transfer_ms = 0.0;
    double kernel_ms = 0.0;

    double throughput = 0.0;

    std::uint64_t timestamp_ns = 0;

    bool valid = false;
};

struct DeviceCost {
    ExecutionDevice device = ExecutionDevice::UNAVAILABLE;

    double estimated_execution_ms = 0.0;
    double estimated_transfer_ms = 0.0;
    double estimated_total_ms = 0.0;

    double confidence = 0.0;

    bool valid = false;
};

struct ExecutionDecision {
    ExecutionDevice selected_device = ExecutionDevice::UNAVAILABLE;

    std::size_t cpu_tracks = 0;
    std::size_t gpu_tracks = 0;

    double predicted_execution_ms = 0.0;

    bool valid = false;
};

} // namespace adaptive
} // namespace kf

#endif
