#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace kf::calibration {

struct BatchTimingPoint {
    std::size_t batch_size = 0;
    double cpu_sequential_ms = 0.0;
    double cpu_parallel_ms = 0.0;
    double gpu_kernel_ms = 0.0;
    double gpu_end_to_end_ms = 0.0;
};

struct CrossoverSummary {
    std::string recommendation = "adaptive";
    std::string filter_label;
    std::size_t cpu_parallel_crossover_batch = 0;
    std::size_t gpu_kernel_crossover_batch = 0;
    std::size_t gpu_end_to_end_crossover_batch = 0;
};

CrossoverSummary analyze_crossover(
    const std::string& filter_label,
    const std::vector<BatchTimingPoint>& points
);

} // namespace kf::calibration
