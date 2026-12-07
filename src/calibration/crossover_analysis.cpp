#include "calibration/crossover_analysis.hpp"

#include <algorithm>

namespace kf::calibration {

CrossoverSummary analyze_crossover(
    const std::string& filter_label,
    const std::vector<BatchTimingPoint>& points
) {
    CrossoverSummary summary{};
    summary.filter_label = filter_label;

    std::vector<BatchTimingPoint> sorted = points;
    std::sort(
        sorted.begin(),
        sorted.end(),
        [](const BatchTimingPoint& a, const BatchTimingPoint& b) {
            return a.batch_size < b.batch_size;
        }
    );

    for (const auto& pt : sorted) {
        if (summary.cpu_parallel_crossover_batch == 0 &&
            pt.cpu_parallel_ms > 0.0 &&
            pt.cpu_parallel_ms < pt.cpu_sequential_ms) {
            summary.cpu_parallel_crossover_batch = pt.batch_size;
        }

        const double best_cpu_ms =
            (pt.cpu_parallel_ms > 0.0 && pt.cpu_parallel_ms < pt.cpu_sequential_ms)
                ? pt.cpu_parallel_ms
                : pt.cpu_sequential_ms;

        if (summary.gpu_kernel_crossover_batch == 0 &&
            pt.gpu_kernel_ms > 0.0 &&
            pt.gpu_kernel_ms < best_cpu_ms) {
            summary.gpu_kernel_crossover_batch = pt.batch_size;
        }

        if (summary.gpu_end_to_end_crossover_batch == 0 &&
            pt.gpu_end_to_end_ms > 0.0 &&
            pt.gpu_end_to_end_ms < best_cpu_ms) {
            summary.gpu_end_to_end_crossover_batch = pt.batch_size;
        }
    }

    return summary;
}

} // namespace kf::calibration
