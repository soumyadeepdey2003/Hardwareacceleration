#include "adaptive/cost_model.hpp"
#include "adaptive/workload_model.hpp"

#include <algorithm>
#include <cmath>

namespace kf {
namespace adaptive {

CostModel::CostModel(const CostModelConfig& config)
    : config_(config) {
}

bool CostModel::configure(
    const CostModelConfig& config
) noexcept {

    if (!std::isfinite(config.cpu_intercept_ms) ||
        !std::isfinite(config.cpu_ms_per_track) ||
        !std::isfinite(config.gpu_intercept_ms) ||
        !std::isfinite(config.gpu_ms_per_track) ||
        !std::isfinite(config.gpu_nonresident_overhead_ms)) {
        return false;
    }

    if (config.cpu_intercept_ms < 0.0 ||
        config.cpu_ms_per_track < 0.0 ||
        config.gpu_intercept_ms < 0.0 ||
        config.gpu_ms_per_track < 0.0 ||
        config.gpu_nonresident_overhead_ms < 0.0) {
        return false;
    }

    config_ = config;
    return true;
}

bool CostModel::estimate_linear_model(
    const std::vector<PerformanceObservation>& observations,
    double& intercept,
    double& slope
) noexcept {

    if (observations.size() < 2) {
        return false;
    }

    double mean_x = 0.0;
    double mean_y = 0.0;

    for (const auto& observation : observations) {
        mean_x += static_cast<double>(observation.track_count);
        mean_y += observation.execution_ms;
    }

    mean_x /= observations.size();
    mean_y /= observations.size();

    double numerator = 0.0;
    double denominator = 0.0;

    for (const auto& observation : observations) {

        const double x =
            static_cast<double>(observation.track_count);

        const double dx = x - mean_x;
        const double dy = observation.execution_ms - mean_y;

        numerator += dx * dy;
        denominator += dx * dx;
    }

    if (denominator <= 1e-12) {
        return false;
    }

    const double fitted_slope = numerator / denominator;
    const double fitted_intercept =
        mean_y - fitted_slope * mean_x;

    if (!std::isfinite(fitted_slope) ||
        !std::isfinite(fitted_intercept) ||
        fitted_slope < 0.0) {
        return false;
    }

    intercept = std::max(0.0, fitted_intercept);
    slope = fitted_slope;

    return true;
}

bool CostModel::estimate(
    const WorkloadFeatures& workload,
    ExecutionDevice device,
    const PerformanceHistory& history,
    DeviceCost& output,
    bool gpu_data_resident
) const {

    output = DeviceCost{};

    if (!WorkloadModel::validate(workload)) {
        return false;
    }

    if (device != ExecutionDevice::CPU &&
        device != ExecutionDevice::GPU) {
        return false;
    }

    double intercept = 0.0;
    double slope = 0.0;

    if (device == ExecutionDevice::CPU) {
        intercept = config_.cpu_intercept_ms;
        slope = config_.cpu_ms_per_track;
    } else {
        intercept = config_.gpu_intercept_ms;
        slope = config_.gpu_ms_per_track;
    }

    bool calibrated = false;

    if (config_.use_history) {

        const auto observations = history.get_history(device);

        calibrated = estimate_linear_model(
            observations,
            intercept,
            slope
        );
    }

    const double tracks =
        static_cast<double>(workload.track_count);

    double predicted_ms = intercept + slope * tracks;

    if (device == ExecutionDevice::GPU &&
        !gpu_data_resident) {

        predicted_ms += config_.gpu_nonresident_overhead_ms;
    }

    if (!std::isfinite(predicted_ms) ||
        predicted_ms < 0.0) {
        return false;
    }

    output.device = device;
    output.estimated_execution_ms = predicted_ms;

    // This is an estimate of the complete GPU path,
    // not an isolated kernel execution estimate.
    output.estimated_total_ms = predicted_ms;

    output.estimated_transfer_ms = 0.0;

    output.confidence = calibrated ? 0.75 : 0.25;
    output.valid = true;

    return true;
}

} // namespace adaptive
} // namespace kf
