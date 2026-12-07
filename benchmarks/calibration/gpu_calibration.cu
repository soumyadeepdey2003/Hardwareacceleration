#include "calibration/calibration_runner.hpp"
#include "calibration/device_profile.hpp"

#include <cstdlib>
#include <iomanip>
#include <iostream>

int main(int argc, char** argv) {
    const auto profile = kf::calibration::detect_device_profile();
    if (!profile.cuda_available) {
        std::cerr << "CUDA device unavailable for GPU calibration benchmark.\n";
        return 1;
    }

    kf::calibration::CalibrationConfig cfg{};
    cfg.batch_sizes = {256, 1024, 4096, 16384, 65536};
    cfg.warmup_runs = (argc > 1) ? static_cast<std::size_t>(std::stoull(argv[1])) : 2u;
    cfg.timed_runs = (argc > 2) ? static_cast<std::size_t>(std::stoull(argv[2])) : 5u;

    const auto report = kf::calibration::run_calibration_suite(cfg);

    std::cout << "[GPU Calibration] device=" << profile.gpu_name
              << " sm=" << profile.gpu_sm_count << "\n\n";
    std::cout << std::left
              << std::setw(10) << "Batch"
              << std::setw(16) << "LKF_Orig_Kern"
              << std::setw(16) << "LKF_Orig_E2E"
              << std::setw(16) << "LKF_Upg_Kern"
              << std::setw(16) << "LKF_Upg_E2E"
              << std::setw(16) << "EKF_Orig_Kern"
              << std::setw(16) << "EKF_Orig_E2E"
              << std::setw(16) << "EKF_Upg_Kern"
              << std::setw(16) << "EKF_Upg_E2E" << '\n';

    std::cout << std::fixed << std::setprecision(4);
    for (std::size_t i = 0; i < report.lkf_original_points.size(); ++i) {
        std::cout << std::left
                  << std::setw(10) << report.lkf_original_points[i].batch_size
                  << std::setw(16) << report.lkf_original_points[i].gpu_kernel_ms
                  << std::setw(16) << report.lkf_original_points[i].gpu_end_to_end_ms
                  << std::setw(16) << report.lkf_upgraded_points[i].gpu_kernel_ms
                  << std::setw(16) << report.lkf_upgraded_points[i].gpu_end_to_end_ms
                  << std::setw(16) << report.ekf_original_points[i].gpu_kernel_ms
                  << std::setw(16) << report.ekf_original_points[i].gpu_end_to_end_ms
                  << std::setw(16) << report.ekf_upgraded_points[i].gpu_kernel_ms
                  << std::setw(16) << report.ekf_upgraded_points[i].gpu_end_to_end_ms << '\n';
    }
    return 0;
}
