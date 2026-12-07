#include "calibration/calibration_runner.hpp"
#include "calibration/device_profile.hpp"

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <vector>

int main(int argc, char** argv) {
    kf::calibration::CalibrationConfig cfg{};
    cfg.batch_sizes = {64, 256, 1024, 4096, 16384};
    cfg.warmup_runs = (argc > 1) ? static_cast<std::size_t>(std::stoull(argv[1])) : 2u;
    cfg.timed_runs = (argc > 2) ? static_cast<std::size_t>(std::stoull(argv[2])) : 5u;

    const auto profile = kf::calibration::detect_device_profile();
    const auto report = kf::calibration::run_calibration_suite(cfg);

    std::cout << "[CPU Calibration] hardware_threads=" << profile.cpu_hardware_threads
              << " openmp_max_threads=" << profile.openmp_max_threads << "\n\n";
    std::cout << std::left
              << std::setw(10) << "Batch"
              << std::setw(16) << "LKF_Orig_Seq"
              << std::setw(16) << "LKF_Orig_Par"
              << std::setw(16) << "LKF_Upg_Seq"
              << std::setw(16) << "LKF_Upg_Par"
              << std::setw(16) << "EKF_Orig_Seq"
              << std::setw(16) << "EKF_Orig_Par"
              << std::setw(16) << "EKF_Upg_Seq"
              << std::setw(16) << "EKF_Upg_Par" << '\n';

    std::cout << std::fixed << std::setprecision(4);
    for (std::size_t i = 0; i < report.lkf_original_points.size(); ++i) {
        std::cout << std::left
                  << std::setw(10) << report.lkf_original_points[i].batch_size
                  << std::setw(16) << report.lkf_original_points[i].cpu_sequential_ms
                  << std::setw(16) << report.lkf_original_points[i].cpu_parallel_ms
                  << std::setw(16) << report.lkf_upgraded_points[i].cpu_sequential_ms
                  << std::setw(16) << report.lkf_upgraded_points[i].cpu_parallel_ms
                  << std::setw(16) << report.ekf_original_points[i].cpu_sequential_ms
                  << std::setw(16) << report.ekf_original_points[i].cpu_parallel_ms
                  << std::setw(16) << report.ekf_upgraded_points[i].cpu_sequential_ms
                  << std::setw(16) << report.ekf_upgraded_points[i].cpu_parallel_ms << '\n';
    }
    return 0;
}
