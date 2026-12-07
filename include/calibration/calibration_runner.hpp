#pragma once

#include "calibration/crossover_analysis.hpp"
#include "calibration/device_profile.hpp"

#include <cstddef>
#include <vector>

namespace kf::calibration {

struct CalibrationConfig {
    std::vector<std::size_t> batch_sizes{64, 256, 1024, 4096, 16384};
    std::size_t warmup_runs = 1;
    std::size_t timed_runs = 3;
    double dt = 0.05;
    double acceleration_noise_std = 0.5;
};

struct CalibrationReport {
    DeviceProfile device;
    std::vector<BatchTimingPoint> lkf_original_points;
    std::vector<BatchTimingPoint> lkf_upgraded_points;
    std::vector<BatchTimingPoint> ekf_original_points;
    std::vector<BatchTimingPoint> ekf_upgraded_points;

    CrossoverSummary lkf_original_crossover;
    CrossoverSummary lkf_upgraded_crossover;
    CrossoverSummary ekf_original_crossover;
    CrossoverSummary ekf_upgraded_crossover;
};

CalibrationReport run_calibration_suite(const CalibrationConfig& config = {});

} // namespace kf::calibration
