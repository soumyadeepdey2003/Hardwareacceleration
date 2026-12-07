#include "calibration/calibration_runner.hpp"
#include "calibration/crossover_analysis.hpp"

#include <iostream>

int main() {
    kf::calibration::CalibrationConfig cfg{};
    cfg.batch_sizes = {32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768};
    cfg.warmup_runs = 2;
    cfg.timed_runs = 5;

    const auto report = kf::calibration::run_calibration_suite(cfg);

    auto print_xover = [](const kf::calibration::CrossoverSummary& x) {
        std::cout << x.filter_label
                  << " | CPU_Parallel_Crossover=" << x.cpu_parallel_crossover_batch
                  << " | GPU_Kernel_Crossover=" << x.gpu_kernel_crossover_batch
                  << " | GPU_E2E_Crossover=" << x.gpu_end_to_end_crossover_batch
                  << " | Note: " << x.recommendation << '\n';
    };

    std::cout << "[Hardware Crossover Measurement]\n";
    print_xover(report.lkf_original_crossover);
    print_xover(report.lkf_upgraded_crossover);
    print_xover(report.ekf_original_crossover);
    print_xover(report.ekf_upgraded_crossover);
    return 0;
}
