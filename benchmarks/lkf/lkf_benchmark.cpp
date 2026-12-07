#include "calibration/calibration_runner.hpp"

#include <iomanip>
#include <iostream>

int main() {
    kf::calibration::CalibrationConfig cfg{};
    cfg.batch_sizes = {64, 256, 1024, 4096, 16384, 65536};
    cfg.warmup_runs = 2;
    cfg.timed_runs = 5;

    const auto report = kf::calibration::run_calibration_suite(cfg);

    std::cout << "[LKF Benchmark: Original vs Upgraded across CPU Seq / CPU Par / CUDA GPU]\n\n";
    std::cout << std::left
              << std::setw(10) << "Batch"
              << std::setw(14) << "Orig_Seq(ms)"
              << std::setw(14) << "Orig_Par(ms)"
              << std::setw(14) << "Orig_GPU(ms)"
              << std::setw(14) << "Upg_Seq(ms)"
              << std::setw(14) << "Upg_Par(ms)"
              << std::setw(14) << "Upg_GPU(ms)" << '\n';

    std::cout << std::fixed << std::setprecision(4);
    for (std::size_t i = 0; i < report.lkf_original_points.size(); ++i) {
        const auto& o = report.lkf_original_points[i];
        const auto& u = report.lkf_upgraded_points[i];
        std::cout << std::left
                  << std::setw(10) << o.batch_size
                  << std::setw(14) << o.cpu_sequential_ms
                  << std::setw(14) << o.cpu_parallel_ms
                  << std::setw(14) << o.gpu_end_to_end_ms
                  << std::setw(14) << u.cpu_sequential_ms
                  << std::setw(14) << u.cpu_parallel_ms
                  << std::setw(14) << u.gpu_end_to_end_ms << '\n';
    }
    return 0;
}
