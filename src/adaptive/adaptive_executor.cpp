#include "adaptive/adaptive_executor.hpp"

#include "adaptive/workload_signature.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace kf {
namespace adaptive {

AdaptiveExecutor::AdaptiveExecutor(
    CalibrationDatabase& database,
    const AdaptiveExecutionConfig& config
)
    : database_(database),
      config_(config),
      current_device_(ExecutionDevice::UNAVAILABLE) {

    configure(config);
}

bool AdaptiveExecutor::configure(
    const AdaptiveExecutionConfig& config
) {

    if (!std::isfinite(config.switching_margin) ||
        config.switching_margin < 0.0 ||
        config.switching_margin >= 1.0)
        return false;

    if (!config.allow_cpu && !config.allow_gpu)
        return false;

    std::lock_guard<std::mutex> lock(mutex_);

    config_ = config;

    return true;
}

ExecutionDevice AdaptiveExecutor::select_device(
    double cpu_cost,
    double gpu_cost,
    bool cpu_available,
    bool gpu_available
) noexcept {

    if (!cpu_available && !gpu_available)
        return ExecutionDevice::UNAVAILABLE;

    if (!cpu_available)
        return ExecutionDevice::GPU;

    if (!gpu_available)
        return ExecutionDevice::CPU;

    if (current_device_ == ExecutionDevice::UNAVAILABLE) {

        return gpu_cost < cpu_cost
            ? ExecutionDevice::GPU
            : ExecutionDevice::CPU;
    }

    const double margin = config_.switching_margin;

    if (current_device_ == ExecutionDevice::CPU) {

        if (gpu_cost < cpu_cost * (1.0 - margin))
            return ExecutionDevice::GPU;

        return ExecutionDevice::CPU;
    }

    if (current_device_ == ExecutionDevice::GPU) {

        if (cpu_cost < gpu_cost * (1.0 - margin))
            return ExecutionDevice::CPU;

        return ExecutionDevice::GPU;
    }

    return ExecutionDevice::UNAVAILABLE;
}

bool AdaptiveExecutor::execute(
    const WorkloadSignature& workload,
    const BackendFunctions& backends,
    AdaptiveExecutionResult& result
) {

    result = AdaptiveExecutionResult{};

    if (!WorkloadSignatureModel::validate(workload))
        return false;

    std::lock_guard<std::mutex> lock(mutex_);

    const bool cpu_available =
        config_.allow_cpu &&
        static_cast<bool>(backends.cpu_execute);

    const bool gpu_available =
        config_.allow_gpu &&
        static_cast<bool>(backends.gpu_execute);

    double cpu_cost = 0.0;
    double gpu_cost = 0.0;

    double cpu_confidence = 0.0;
    double gpu_confidence = 0.0;

    const bool cpu_calibrated =
        cpu_available &&
        database_.estimate(
            workload,
            ExecutionDevice::CPU,
            cpu_cost,
            cpu_confidence
        );

    const bool gpu_calibrated =
        gpu_available &&
        database_.estimate(
            workload,
            ExecutionDevice::GPU,
            gpu_cost,
            gpu_confidence
        );

    // Without calibration, execute on the CPU.
    // This avoids assuming that a GPU is always faster.
    // A separate calibration stage must establish GPU cost.
    if (!cpu_calibrated && !gpu_calibrated) {

        if (!cpu_available)
            return false;

        current_device_ = ExecutionDevice::CPU;

        result.selected_device = current_device_;

        const auto start =
            std::chrono::steady_clock::now();

        result.execution_success =
            backends.cpu_execute();

        const auto stop =
            std::chrono::steady_clock::now();

        result.actual_execution_ms =
            std::chrono::duration<double, std::milli>(
                stop - start
            ).count();

        result.calibration_updated = false;

        return result.execution_success;
    }

    // If only one backend has calibration, do not
    // automatically assume the uncalibrated backend wins.
    if (!cpu_calibrated)
        cpu_cost = INFINITY;

    if (!gpu_calibrated)
        gpu_cost = INFINITY;

    const ExecutionDevice selected =
        select_device(
            cpu_cost,
            gpu_cost,
            cpu_calibrated,
            gpu_calibrated
        );

    if (selected == ExecutionDevice::UNAVAILABLE)
        return false;

    const auto start =
        std::chrono::steady_clock::now();

    bool success = false;

    if (selected == ExecutionDevice::CPU)
        success = backends.cpu_execute();
    else
        success = backends.gpu_execute();

    const auto stop =
        std::chrono::steady_clock::now();

    result.selected_device = selected;

    result.predicted_ms =
        selected == ExecutionDevice::CPU
            ? cpu_cost
            : gpu_cost;

    result.confidence =
        selected == ExecutionDevice::CPU
            ? cpu_confidence
            : gpu_confidence;

    result.actual_execution_ms =
        std::chrono::duration<double, std::milli>(
            stop - start
        ).count();

    result.execution_success = success;

    if (!success)
        return false;

    current_device_ = selected;

    return true;
}

ExecutionDevice AdaptiveExecutor::current_device() const noexcept {

    std::lock_guard<std::mutex> lock(mutex_);

    return current_device_;
}

void AdaptiveExecutor::reset() noexcept {

    std::lock_guard<std::mutex> lock(mutex_);

    current_device_ = ExecutionDevice::UNAVAILABLE;
}

}
}