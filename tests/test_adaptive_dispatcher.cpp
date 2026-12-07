#include "calibration/calibration_report.hpp"
#include "calibration/calibration_runner.hpp"
#include "calibration/device_profile.hpp"

#include <iostream>

int main() {
    const auto dev = kf::calibration::detect_device_profile();
    if (dev.cpu_hardware_threads == 0) {
        std::cerr << "[FAIL] detect_device_profile reported 0 CPU threads\n";
        return 1;
    }

    kf::calibration::CalibrationConfig cfg{};
    cfg.batch_sizes = {32, 256, 2048};
    cfg.warmup_runs = 1;
    cfg.timed_runs = 2;

    const auto report = kf::calibration::run_calibration_suite(cfg);
    if (report.lkf_upgraded_points.size() != 3 || report.ekf_upgraded_points.size() != 3) {
        std::cerr << "[FAIL] Calibration report missing timing points\n";
        return 1;
    }

    const std::string md = kf::calibration::format_calibration_markdown(report);
    const std::string json = kf::calibration::format_calibration_json(report);
    if (md.empty() || json.empty()) {
        std::cerr << "[FAIL] Empty calibration report formatting output\n";
        return 1;
    }

    std::cout << "[PASS] Calibration & Adaptive Crossover Suite verified (CPU threads="
              << dev.cpu_hardware_threads << ", CUDA=" << (dev.cuda_available ? "yes" : "no") << ")\n";
    return 0;
}
