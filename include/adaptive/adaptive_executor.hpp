#ifndef KF_ADAPTIVE_EXECUTOR_HPP
#define KF_ADAPTIVE_EXECUTOR_HPP

#include "adaptive/adaptive_types.hpp"
#include "adaptive/calibration_database.hpp"

#include <functional>
#include <mutex>

namespace kf {
namespace adaptive {

struct AdaptiveExecutionConfig {

    double switching_margin = 0.10;

    bool allow_cpu = true;
    bool allow_gpu = true;

    bool reassess_every_batch = true;

};

struct BackendFunctions {

    std::function<bool()> cpu_execute;

    std::function<bool()> gpu_execute;

};

struct AdaptiveExecutionResult {

    ExecutionDevice selected_device =
        ExecutionDevice::UNAVAILABLE;

    double predicted_ms = 0.0;

    double actual_execution_ms = 0.0;

    double confidence = 0.0;

    bool execution_success = false;

    bool calibration_updated = false;

};

class AdaptiveExecutor {
public:

    AdaptiveExecutor(
        CalibrationDatabase& database,
        const AdaptiveExecutionConfig& config =
            AdaptiveExecutionConfig{}
    );

    bool configure(
        const AdaptiveExecutionConfig& config
    );

    bool execute(
        const WorkloadSignature& workload,
        const BackendFunctions& backends,
        AdaptiveExecutionResult& result
    );

    ExecutionDevice current_device() const noexcept;

    void reset() noexcept;

private:

    CalibrationDatabase& database_;

    AdaptiveExecutionConfig config_;

    ExecutionDevice current_device_;

    mutable std::mutex mutex_;

    ExecutionDevice select_device(
        double cpu_cost,
        double gpu_cost,
        bool cpu_available,
        bool gpu_available
    ) noexcept;

};

}
}

#endif