#ifndef KF_ADAPTIVE_COST_MODEL_HPP
#define KF_ADAPTIVE_COST_MODEL_HPP

#include "adaptive/adaptive_types.hpp"
#include "adaptive/performance_history.hpp"

namespace kf {
namespace adaptive {

struct CostModelConfig {
    double cpu_intercept_ms = 0.02;
    double cpu_ms_per_track = 0.0001;

    double gpu_intercept_ms = 0.8;
    double gpu_ms_per_track = 0.00002;

    double gpu_nonresident_overhead_ms = 0.0;

    bool use_history = true;
};

class CostModel {
public:

    explicit CostModel(
        const CostModelConfig& config = CostModelConfig{}
    );

    bool configure(
        const CostModelConfig& config
    ) noexcept;

    bool estimate(
        const WorkloadFeatures& workload,
        ExecutionDevice device,
        const PerformanceHistory& history,
        DeviceCost& output,
        bool gpu_data_resident = false
    ) const;

private:

    CostModelConfig config_;

    static bool estimate_linear_model(
        const std::vector<PerformanceObservation>& observations,
        double& intercept,
        double& slope
    ) noexcept;

};

} // namespace adaptive
} // namespace kf

#endif
